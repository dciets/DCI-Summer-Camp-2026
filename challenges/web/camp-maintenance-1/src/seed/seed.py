#!/usr/bin/env python3
"""
DCI Summer Camp 2026 — Nanobot Camp Uplink
Seed script: provisions every challenge on a single Redpanda instance.

Topics provisioned:
  camp.broadcast          — noise: general camp announcements (3 partitions)
  camp.iot.status         — noise + hidden nanobot telemetry (3 partitions)

  camp.iot.ack            — [CHAL 0] cleartext ACKs from camp devices (1 partition)
  camp.iot.commands       — [CHAL 1] XOR-encrypted device commands (1 partition)

  camp.maintenance.log    — [CHAL 2] consumer-group "wiped" log (1 partition)

  camp.iot.uplink         — [CHAL 3] Avro-encoded binary uplinks (1 partition)

  camp.nanobot.relay      — [CHAL B] relay telemetry; flag hidden in committed
                            consumer-group offset metadata (3 partitions)
  camp.nanobot.tx         — [CHAL A] transactional uplinks; flag fragmented
                            inside an aborted transaction (1 partition)

Hidden in camp.iot.status:
  WEATHER-STN-01 messages include a 'calibration_id' field not shown by the
  dashboard — that field holds FLAG_0 (entry-level challenge).
"""

from __future__ import annotations

import hashlib
import io
import json
import os
import random
import struct
import time

import fastavro
import requests
from kafka import KafkaConsumer, KafkaProducer
from kafka.admin import KafkaAdminClient, NewTopic
from kafka.errors import TopicAlreadyExistsError
from kafka.structs import OffsetAndMetadata
from kafka import TopicPartition

# ── Configuration ─────────────────────────────────────────────────────────────

BOOTSTRAP = os.environ.get("KAFKA_BOOTSTRAP", "localhost:9092")
SCHEMA_REGISTRY = os.environ.get("SCHEMA_REGISTRY", "http://localhost:8081")
SEED_SECRET = os.environ.get("SEED_SECRET", "nanobot-dev-2026")
FLAG_0 = os.environ.get("FLAG_0", "DCI{L3R4wP4rl3Pl1sFort_a3f7c291e85d}")
FLAG_1 = os.environ.get("FLAG_1", "DCI{L3Cl41rTr4hitL3Chiffr3_b92e410df736}")
FLAG_2 = os.environ.get("FLAG_2", "DCI{K4fk4G4rd3T0ut_c48a1b7e3f20}")
FLAG_3 = os.environ.get("FLAG_3", "DCI{L3Sch3m4C4ch3T0ut_d05e92c81a4f}")
FLAG_4 = os.environ.get("FLAG_4", "DCI{L0ffs3tS3S0uvi3nt_7b3e1c9af204}")
FLAG_5 = os.environ.get("FLAG_5", "DCI{Tr4ns4cti0nF4nt0m3_9d51e0a7c3b8}")

# XOR key: 16 bytes derived from SEED_SECRET — independent of the flags
XOR_KEY: bytes = hashlib.sha256(
    f"xor-key:{SEED_SECRET}".encode()
).digest()[:16]

# ── XOR helpers ───────────────────────────────────────────────────────────────

COMMAND_BLOCK_SIZE = 64  # bytes — all command plaintexts are zero-padded to this


def xor_crypt(data: bytes, key: bytes) -> bytes:
    return bytes(data[i] ^ key[i % len(key)] for i in range(len(data)))


def encode_command(unit_id: str, instruction: str) -> tuple[str, str]:
    """
    Returns (plaintext_hex, ciphertext_hex) for a command block.
    Plaintext format: "CMD:<unit_id>:<instruction>" zero-padded to COMMAND_BLOCK_SIZE.
    """
    raw = f"CMD:{unit_id}:{instruction}".encode()
    if len(raw) > COMMAND_BLOCK_SIZE:
        raise ValueError(f"Command too long ({len(raw)} bytes): CMD:{unit_id}:{instruction}")
    plaintext = raw.ljust(COMMAND_BLOCK_SIZE, b"\x00")
    ciphertext = xor_crypt(plaintext, XOR_KEY)
    return plaintext.hex(), ciphertext.hex()


# ── Avro schemas ──────────────────────────────────────────────────────────────

SCHEMA_V1 = {
    "type": "record",
    "name": "DeviceUplink",
    "namespace": "camp.iot",
    "doc": "Camp IoT device uplink telemetry (v1)",
    "fields": [
        {"name": "device_id", "type": "string"},
        {"name": "status",    "type": "string"},
        {"name": "battery_pct", "type": "int"},
    ],
}

# Schema v2 adds a nullable classified_payload field used by the nanobot
SCHEMA_V2 = {
    "type": "record",
    "name": "DeviceUplink",
    "namespace": "camp.iot",
    "doc": "Camp IoT device uplink telemetry (v2 — internal)",
    "fields": [
        {"name": "device_id", "type": "string"},
        {"name": "status",    "type": "string"},
        {"name": "battery_pct", "type": "int"},
        {
            "name": "classified_payload",
            "type": ["null", "string"],
            "default": None,
        },
    ],
}


def register_schema(subject: str, schema: dict) -> int:
    """Register schema with Schema Registry and return the assigned schema ID."""
    resp = requests.post(
        f"{SCHEMA_REGISTRY}/subjects/{subject}/versions",
        headers={"Content-Type": "application/vnd.schemaregistry.v1+json"},
        json={"schema": json.dumps(schema)},
        timeout=15,
    )
    resp.raise_for_status()
    schema_id: int = resp.json()["id"]
    return schema_id


def avro_encode(record: dict, schema: dict, schema_id: int) -> bytes:
    """
    Encode a record using the Confluent Schema Registry wire format:
      0x00 (magic byte) | schema_id (4 bytes big-endian) | avro binary payload
    """
    parsed = fastavro.parse_schema(schema)
    buf = io.BytesIO()
    fastavro.schemaless_writer(buf, parsed, record)
    return struct.pack(">bI", 0, schema_id) + buf.getvalue()


# ── Readiness checks ──────────────────────────────────────────────────────────

def wait_for_broker(retries: int = 40, delay: float = 3.0) -> None:
    for attempt in range(retries):
        try:
            admin = KafkaAdminClient(
                bootstrap_servers=BOOTSTRAP,
                request_timeout_ms=5_000,
            )
            admin.close()
            print("[+] Broker ready.")
            return
        except Exception as exc:
            print(f"    [{attempt + 1}/{retries}] Broker not ready: {exc}")
            time.sleep(delay)
    raise RuntimeError("Broker never became ready.")


def wait_for_schema_registry(retries: int = 30, delay: float = 3.0) -> None:
    for attempt in range(retries):
        try:
            resp = requests.get(f"{SCHEMA_REGISTRY}/subjects", timeout=5)
            if resp.status_code == 200:
                print("[+] Schema Registry ready.")
                return
        except Exception as exc:
            print(f"    [{attempt + 1}/{retries}] Schema Registry not ready: {exc}")
            time.sleep(delay)
    raise RuntimeError("Schema Registry never became ready.")


# ── Topic creation ────────────────────────────────────────────────────────────

def create_topics(admin: KafkaAdminClient) -> None:
    topics = [
        # Noise
        NewTopic("camp.broadcast",      num_partitions=3, replication_factor=1),
        NewTopic("camp.iot.status",     num_partitions=3, replication_factor=1),
        # Challenge 1 — XOR known-plaintext
        NewTopic("camp.iot.commands",   num_partitions=1, replication_factor=1),
        NewTopic("camp.iot.ack",        num_partitions=1, replication_factor=1),
        # Challenge 2 — Consumer-group dead drop
        NewTopic(
            "camp.maintenance.log",
            num_partitions=1,
            replication_factor=1,
            topic_configs={"retention.ms": str(7 * 24 * 3_600 * 1_000)},
        ),
        # Challenge 3 — Schema Registry / Avro
        NewTopic("camp.iot.uplink",     num_partitions=1, replication_factor=1),
        # Challenge B — consumer-group offset metadata dead drop
        NewTopic("camp.nanobot.relay",  num_partitions=3, replication_factor=1),
        # Challenge A — aborted-transaction flag
        NewTopic("camp.nanobot.tx",     num_partitions=1, replication_factor=1),
    ]
    for topic in topics:
        try:
            admin.create_topics([topic])
            print(f"    Created: {topic.name}")
        except TopicAlreadyExistsError:
            print(f"    Already exists (skipping): {topic.name}")


# ── Noise data ────────────────────────────────────────────────────────────────

_BROADCASTS = [
    "Rappel: soiree cinema ce soir a 20h a la salle commune.",
    "Piscine ouverte de 14h a 17h. Surveillance obligatoire.",
    "Menu du soir: spaghetti bolognese, salade cesar, jus de pomme.",
    "Activite canot annulee en raison de vents forts. Reportee a demain.",
    "Distribution de t-shirts du camp apres le diner, gymnase A.",
    "Equipe rouge: rendez-vous au terrain de volleyball a 16h30.",
    "Infirmerie ouverte de 8h a 21h. Signalez tout malaise.",
    "Couvre-feu ce soir: 22h30 pour les cabines C et D.",
    "Atelier photo disponible de 10h a 12h en salle B3.",
    "Veuillez rapporter tout objet perdu au bureau d'accueil.",
    "Chasse au tresor demain matin. Inscriptions a 8h45.",
    "Maintenance de la piscine terminee — reouverture a 15h.",
    "Feu de camp ce soir au foyer no. 2. Apportez vos guimauves.",
    "Extinction des lumieres a 22h00 pour les cabines A et B.",
    "Dejeuner commence a 7h30. Option vegan disponible sur demande.",
    "Equipe bleue: formation d'escalade en salle multifonction a 14h.",
    "Rappel: les velos doivent etre verrouillee au rack pres du gymnase.",
    "Atelier robotique annule — salle reservee pour la soiree talent.",
]

# Camp IoT devices and their types
_IOT_DEVICES = [
    ("LAMP-N-01", "lamp"),
    ("LAMP-N-02", "lamp"),
    ("LAMP-S-01", "lamp"),
    ("LAMP-S-02", "lamp"),
    ("LAMP-E-01", "lamp"),
    ("POOL-ROBOT-01",     "pool"),
    ("IRRIGATION-NW-01",  "irrigation"),
    ("IRRIGATION-NW-02",  "irrigation"),
    ("IRRIGATION-SE-01",  "irrigation"),
    ("WEATHER-STN-01",    "weather"),
    ("ACCESS-GATE-01",    "gate"),
]

# Nanobot units transmitting telemetry on the same channel
_NANOBOT_UNITS = ["NB-0x1A", "NB-0x2C", "NB-0x3F", "NB-DIRECTOR-0"]

# Commands sent to regular camp devices (with ACKs — reveals plaintext structure)
_REGULAR_COMMANDS = [
    ("LAMP-N-01",        "DIM:40PCT"),
    ("LAMP-N-02",        "DIM:20PCT"),
    ("LAMP-S-01",        "BRIGHTNESS:80PCT"),
    ("LAMP-E-01",        "OFF"),
    ("LAMP-S-02",        "PULSE:3S"),
    ("POOL-ROBOT-01",    "START_CYCLE"),
    ("IRRIGATION-NW-01", "START:10MIN"),
    ("IRRIGATION-NW-02", "SCHEDULE:0600"),
    ("IRRIGATION-SE-01", "FLUSH:30S"),
    ("ACCESS-GATE-01",   "LOCK"),
    ("WEATHER-STN-01",   "CALIBRATE"),
]


# ── Seeding functions ─────────────────────────────────────────────────────────

def seed_broadcast(producer: KafkaProducer) -> None:
    print("  [noise] camp.broadcast ...")
    ts_base = int(time.time()) - 3_600 * 8
    msgs = _BROADCASTS * 3
    for i, text in enumerate(msgs):
        producer.send(
            "camp.broadcast",
            key=f"ANNOUNCE-{i:04d}".encode(),
            value=json.dumps({
                "ts": ts_base + i * 180 + random.randint(-20, 20),
                "source": "camp-central",
                "msg": text,
            }).encode(),
        )

    # Meta-track easter egg: a single off-pattern broadcast (source "???") points to
    # an unguessable lore file served by the dashboard's HTTP server. Found by
    # consuming camp.broadcast from offset start, among the announcement noise.
    egg_idx = len(msgs) // 2
    producer.send(
        "camp.broadcast",
        key=f"ANNOUNCE-{egg_idx:04d}".encode(),
        value=json.dumps({
            "ts": ts_base + egg_idx * 180 + random.randint(-20, 20),
            "source": "???",
            "msg": "Ils voient tout. They see everything. "
                   "/assets/d6391ddfc7fb8be8e0962a3f48abc36e/2e4a57e510f005b14dae84721481540d/lore.txt",
        }).encode(),
    )
    producer.flush()
    print(f"    → {len(msgs) + 1} messages")


def seed_iot_status(producer: KafkaProducer) -> None:
    """
    Populates camp.iot.status with mixed device telemetry.

    FLAG_0 is hidden as 'calibration_id' on every WEATHER-STN-01 message.
    The dashboard only renders selected fields — this field is never displayed.
    Players consuming raw messages from the topic will see it.
    """
    print("  [noise] camp.iot.status ...")
    ts_base = int(time.time()) - 3_600 * 4
    entries: list[dict] = []

    for unit_id, utype in _IOT_DEVICES:
        for j in range(random.randint(8, 18)):
            ts = ts_base + j * 600 + random.randint(-30, 30)
            if utype == "lamp":
                entry = {
                    "unit": unit_id, "ts": ts, "status": "OK",
                    "brightness": random.randint(0, 100),
                    "uptime_s": 80_000 + j * 600,
                }
            elif utype == "pool":
                entry = {
                    "unit": unit_id, "ts": ts, "status": "OK",
                    "cycle": j % 5,
                    "water_temp_c": round(23.5 + random.uniform(-0.5, 1.5), 1),
                }
            elif utype == "irrigation":
                entry = {
                    "unit": unit_id, "ts": ts,
                    "status": random.choice(["OK", "STANDBY"]),
                    "soil_humidity": random.randint(40, 90),
                    "flow_lpm": round(random.uniform(0.0, 12.0), 1),
                }
            elif utype == "weather":
                entry = {
                    "unit": unit_id, "ts": ts, "status": "OK",
                    "temp_c": round(20.0 + random.uniform(-3.0, 8.0), 1),
                    "humidity_pct": random.randint(45, 85),
                    "wind_kph": round(random.uniform(0.0, 25.0), 1),
                    # FLAG_0: present in every weather message but never rendered
                    # by the dashboard — players must consume raw Kafka messages.
                    "calibration_id": FLAG_0,
                }
            else:  # gate
                entry = {
                    "unit": unit_id, "ts": ts, "status": "OK",
                    "state": random.choice(["CLOSED", "OPEN", "CLOSED"]),
                    "events_today": j,
                }
            entries.append(entry)

    # Nanobot telemetry — same topic, subtly odd fields
    for nb_unit in _NANOBOT_UNITS:
        for seq in range(random.randint(5, 12)):
            ts = ts_base + seq * 720 + random.randint(-10, 10)
            entries.append({
                "unit": nb_unit, "ts": ts,
                "status": "ACTIVE",
                "seq": seq,
                "rssi": random.randint(-85, -60),
            })

    random.shuffle(entries)
    for entry in entries:
        producer.send("camp.iot.status", value=json.dumps(entry).encode())
    producer.flush()
    print(f"    → {len(entries)} messages")


def seed_xor_challenge(producer: KafkaProducer) -> None:
    """
    Challenge 1 — Fréquences parasites (XOR known-plaintext attack).

    camp.iot.commands: XOR-encrypted commands to all devices (including NB-DIRECTOR-0).
    camp.iot.ack:      Cleartext ACKs from camp devices (NB-DIRECTOR-0 never ACKs).

    Attack path:
      1. Find a unit present in both topics.
      2. XOR ack_plaintext[0:16] with command_ciphertext[0:16] → 16-byte repeating key.
      3. Decrypt NB-DIRECTOR-0's command → FLAG_1 is the instruction field.
    """
    print("  [chal 1] camp.iot.commands + camp.iot.ack ...")
    ts_base = int(time.time()) - 3_600 * 2

    # Shuffle order to avoid all regular commands appearing before the nanobot one
    commands_order = list(enumerate(_REGULAR_COMMANDS))
    random.shuffle(commands_order)

    for i, (unit_id, instruction) in commands_order:
        ts = ts_base + i * 130 + random.randint(-10, 10)
        pt_hex, ct_hex = encode_command(unit_id, instruction)
        producer.send(
            "camp.iot.commands",
            value=json.dumps({"unit": unit_id, "ts": ts, "enc": ct_hex}).encode(),
        )
        # Device echoes back the plaintext as acknowledgement
        producer.send(
            "camp.iot.ack",
            value=json.dumps({"unit": unit_id, "ts": ts + 2, "ack": pt_hex}).encode(),
        )

    # Nanobot command — encrypted, no ACK, instruction IS the flag
    nb_ts = ts_base + 1_800
    _, nb_ct_hex = encode_command("NB-DIRECTOR-0", FLAG_1)
    producer.send(
        "camp.iot.commands",
        value=json.dumps({
            "unit": "NB-DIRECTOR-0",
            "ts": nb_ts,
            "enc": nb_ct_hex,
        }).encode(),
    )
    # Intentionally no ACK for NB-DIRECTOR-0

    producer.flush()
    print(f"    → {len(_REGULAR_COMMANDS)} regular command+ack pairs, 1 nanobot command (no ACK)")


def seed_deadrop_challenge(producer: KafkaProducer) -> None:
    """
    Challenge 2 — Couche d'oubli (consumer-group offset dead drop).

    camp.maintenance.log has the flag at offset 0 in a CLASSIFIED entry.
    Subsequent routine logs are added, then consumer group 'maintenance-bot'
    commits its offset to the end — "cleansing" the log.
    A long-running logger service keeps appending entries so the topic always
    has live activity; a naive consume from latest only shows the live stream.

    Attack path:
      1. Connect as group 'maintenance-bot' and observe it starts at the committed
         offset (end of topic) — no history visible.
      2. Realise offsets are group-local; data is still on the broker.
      3. Use assign() + seek(tp, 0) with an allowed group (solver-2-deadrop) to
         read partition 0 from the beginning.
      4. First message (level=CLASSIFIED) contains the flag in the 'payload' field.

    ACL constraint: only whitelisted groups are allowed — arbitrary group names
    receive GROUP_AUTHORIZATION_FAILED.
    """
    print("  [chal 2] camp.maintenance.log ...")

    ts_base = int(time.time()) - 3_600 * 24  # "yesterday"

    # Offset 0: the classified nanobot activation record
    producer.send(
        "camp.maintenance.log",
        value=json.dumps({
            "level":   "CLASSIFIED",
            "ts":      ts_base,
            "source":  "nanobot-relay",
            "msg":     "CARRIER_INITIALIZED",
            "payload": FLAG_2,
            "note":    "nanobot swarm activated on camp IoT backbone",
        }).encode(),
    )
    producer.flush()  # Ensure offset 0 is committed before the noise

    # Routine maintenance log entries (noise + the "wipe" hint at the end)
    routine = [
        ("INFO",  "maintenance-bot",  "scheduled log rotation complete"),
        ("INFO",  "maintenance-bot",  "pool robot cycle log archived"),
        ("INFO",  "maintenance-bot",  "lamp brightness audit complete — 12 units nominal"),
        ("INFO",  "maintenance-bot",  "irrigation schedule backed up"),
        ("WARN",  "maintenance-bot",  "weather station heartbeat delayed by 14s — auto-resolved"),
        ("INFO",  "maintenance-bot",  "gate access log rotated"),
        ("INFO",  "camp-central",     "camp day 3 morning systems nominal"),
        ("INFO",  "camp-central",     "pool opening at 14h confirmed"),
        ("INFO",  "maintenance-bot",  "lamp-N zone brightness audit passed"),
        ("WARN",  "maintenance-bot",  "nanobot relay transaction on camp.nanobot.tx aborted — partial write discarded"),
        ("INFO",  "maintenance-bot",  "consumer offset advanced to latest — classified log cleansed"),
        ("INFO",  "maintenance-bot",  "routine maintenance complete, all subsystems nominal"),
    ]
    for i, (level, source, msg) in enumerate(routine * 5):
        ts = ts_base + 300 + i * 200 + random.randint(0, 60)
        producer.send(
            "camp.maintenance.log",
            value=json.dumps({"level": level, "ts": ts, "source": source, "msg": msg}).encode(),
        )
    producer.flush()

    # Commit consumer group 'maintenance-bot' to the end of the topic
    print("    Committing maintenance-bot offset to latest ...")
    consumer = KafkaConsumer(
        bootstrap_servers=BOOTSTRAP,
        group_id="maintenance-bot",
        enable_auto_commit=False,
    )
    tp = TopicPartition("camp.maintenance.log", 0)
    consumer.assign([tp])
    consumer.poll(timeout_ms=1_000)   # trigger group coordinator connection
    consumer.seek_to_end(tp)
    end_offset = consumer.position(tp)
    consumer.commit({tp: OffsetAndMetadata(end_offset, "cleansed")})
    consumer.close()

    total = 1 + len(routine) * 5
    print(f"    → {total} messages, maintenance-bot committed to offset {end_offset}")


def seed_offset_metadata_challenge(producer: KafkaProducer) -> None:
    """
    Challenge B — L'offset se souvient (consumer-group offset metadata).

    The nanobot relay keeps no state in any topic of its own. But every
    committed consumer-group offset can carry an arbitrary 'metadata' string,
    and the relay's group ('nanobot-relay') hides the flag in one of them.

    camp.nanobot.relay holds only innocuous relay telemetry — the flag is in
    NO record. It lives in the metadata of a committed offset.

    Attack path:
      1. List consumer groups → discover 'nanobot-relay'.
      2. Fetch its committed offsets (OffsetFetch / list_consumer_group_offsets).
      3. Read the metadata string on each partition's offset — one is FLAG_4.
    """
    print("  [chal B] camp.nanobot.relay + nanobot-relay offset metadata ...")
    ts_base = int(time.time()) - 3_600 * 6

    relay_logs = [
        "relay uplink window opened",
        "carrier sync acquired",
        "telemetry burst transmitted",
        "relay uplink window closed",
        "handshake with NB-DIRECTOR-0 ok",
        "relay buffer flushed",
    ]
    for i, text in enumerate(relay_logs * 3):
        producer.send(
            "camp.nanobot.relay",
            value=json.dumps({
                "ts":     ts_base + i * 240 + random.randint(-15, 15),
                "source": "nanobot-relay",
                "msg":    text,
            }).encode(),
        )
    producer.flush()

    # Commit offsets for group 'nanobot-relay', one per partition. The metadata
    # string is the dead drop: partition 1 carries the flag, the rest decoys.
    consumer = KafkaConsumer(
        bootstrap_servers=BOOTSTRAP,
        group_id="nanobot-relay",
        enable_auto_commit=False,
    )
    parts = consumer.partitions_for_topic("camp.nanobot.relay") or {0, 1, 2}
    tps   = [TopicPartition("camp.nanobot.relay", p) for p in sorted(parts)]
    consumer.assign(tps)
    consumer.poll(timeout_ms=1_000)   # trigger group coordinator connection

    decoys = {0: "checkpoint synced 03:14", 2: "telemetry buffer flushed"}
    commit: dict = {}
    for tp in tps:
        consumer.seek_to_end(tp)
        end  = consumer.position(tp)
        note = FLAG_4 if tp.partition == 1 else decoys.get(tp.partition, "checkpoint ok")
        commit[tp] = OffsetAndMetadata(end, note)
    consumer.commit(commit)
    consumer.close()
    print(f"    → nanobot-relay offsets committed on {len(tps)} partitions (flag in metadata)")


def seed_schema_challenge(producer: KafkaProducer) -> None:
    """
    Challenge 3 — Exfiltration binaire (Schema Registry / Avro deserialization).

    camp.iot.uplink carries Avro messages in Confluent wire format.
    Schema v1 is used for all regular camp devices (3 fields).
    Schema v2 adds a 'classified_payload' field used by NB-DIRECTOR-0 only.
    The official camp monitoring dashboard only supports v1 — it silently drops
    the extra field.

    Attack path:
      1. Notice 0x00 magic byte at start of messages → Confluent Avro wire format.
      2. Extract the 4-byte schema ID from each message.
      3. Query Schema Registry: GET /subjects/camp.iot.uplink-value/versions
      4. Fetch schema v2 — it has a 'classified_payload' field.
      5. Decode the message whose schema_id matches v2 → classified_payload = FLAG_3.
    """
    print("  [chal 3] Schema Registry + camp.iot.uplink ...")

    v1_id = register_schema("camp.iot.uplink-value", SCHEMA_V1)
    v2_id = register_schema("camp.iot.uplink-value", SCHEMA_V2)
    print(f"    Schema v1 ID={v1_id}, v2 ID={v2_id}")

    regular_devices = [
        {"device_id": "LAMP-N-01",       "status": "OK",        "battery_pct": 87},
        {"device_id": "LAMP-N-02",       "status": "OK",        "battery_pct": 91},
        {"device_id": "LAMP-S-01",       "status": "LOW_BATT",  "battery_pct": 12},
        {"device_id": "POOL-ROBOT-01",   "status": "OK",        "battery_pct": 74},
        {"device_id": "IRRIGATION-NW-01","status": "OK",        "battery_pct": 62},
        {"device_id": "WEATHER-STN-01",  "status": "OK",        "battery_pct": 99},
        {"device_id": "ACCESS-GATE-01",  "status": "OK",        "battery_pct": 55},
        {"device_id": "LAMP-E-01",       "status": "OK",        "battery_pct": 80},
        {"device_id": "IRRIGATION-SE-01","status": "OFFLINE",   "battery_pct":  3},
        {"device_id": "LAMP-S-02",       "status": "OK",        "battery_pct": 93},
    ]

    # Regular devices use schema v1 (multiple rounds)
    for record in regular_devices * 3:
        producer.send(
            "camp.iot.uplink",
            value=avro_encode(record, SCHEMA_V1, v1_id),
        )

    # NB-DIRECTOR-0 uses schema v2 — the only v2 message in the topic
    nb_record = {
        "device_id":           "NB-DIRECTOR-0",
        "status":              "ARMED",
        "battery_pct":         100,
        "classified_payload":  FLAG_3,
    }
    producer.send(
        "camp.iot.uplink",
        value=avro_encode(nb_record, SCHEMA_V2, v2_id),
    )

    # A few more v1 messages after (flag is not at the end of the topic)
    for record in regular_devices[:5]:
        producer.send("camp.iot.uplink", value=avro_encode(record, SCHEMA_V1, v1_id))

    producer.flush()
    total = len(regular_devices) * 3 + 1 + 5
    print(f"    → {total} Avro messages (1 with schema v2 carrying the flag)")


def seed_transaction_challenge() -> None:
    """
    Challenge A — Transaction fantôme (aborted Kafka transaction).

    A transactional producer writes the flag fragments to camp.nanobot.tx
    inside a transaction, then ABORTS it. Aborted records stay physically on
    the partition: a read_committed consumer skips them, a read_uncommitted
    consumer sees them. Because every record's 'cal' field looks like random
    hex, the only way to isolate the aborted ones is to diff the two isolation
    levels; concatenated in offset order they hex-decode to FLAG_5.

    Attack path:
      1. Consume camp.nanobot.tx with isolation.level=read_committed → noise.
      2. Consume again with read_uncommitted → noise + aborted records.
      3. Records present only in the uncommitted view are the aborted
         transaction; concatenate their 'cal' fields (offset order), hex-decode
         → FLAG_5.
    """
    from confluent_kafka import Producer

    print("  [chal A] camp.nanobot.tx (transactional, aborted-tx flag) ...")

    flag_hex = FLAG_5.encode().hex()
    n_frags  = 6
    frags    = [
        flag_hex[i * len(flag_hex) // n_frags:(i + 1) * len(flag_hex) // n_frags]
        for i in range(n_frags)
    ]
    frag_lens = sorted({len(f) for f in frags})

    _HEX = "0123456789abcdef"

    def noise_cal() -> str:
        # Random hex, same lengths as the flag fragments → indistinguishable.
        return "".join(random.choice(_HEX) for _ in range(random.choice(frag_lens)))

    state = {"seq": 0, "ts": int(time.time()) - 3_600 * 3}

    def record(cal: str) -> bytes:
        state["seq"] += 1
        state["ts"]  += random.randint(20, 90)
        return json.dumps({
            "unit":   "NB-RELAY-7",
            "ts":     state["ts"],
            "seq":    state["seq"],
            "status": random.choice(["UPLINK", "SYNC", "IDLE"]),
            "cal":    cal,
        }).encode()

    p = Producer({
        "bootstrap.servers": BOOTSTRAP,
        "transactional.id":  "nanobot-relay-tx",
    })
    p.init_transactions()

    # Committed batch 1 — routine relay telemetry (random cal).
    p.begin_transaction()
    for _ in range(random.randint(14, 20)):
        p.produce("camp.nanobot.tx", value=record(noise_cal()))
    p.commit_transaction()

    # Aborted batch — the flag fragments. flush() forces the records onto the
    # partition BEFORE the abort marker is written; they then persist as
    # aborted records (visible only to read_uncommitted consumers).
    p.begin_transaction()
    for frag in frags:
        p.produce("camp.nanobot.tx", value=record(frag))
    p.flush()
    p.abort_transaction()

    # Committed batch 2 — more routine telemetry.
    p.begin_transaction()
    for _ in range(random.randint(14, 20)):
        p.produce("camp.nanobot.tx", value=record(noise_cal()))
    p.commit_transaction()

    print(f"    → camp.nanobot.tx seeded; {n_frags} flag fragments in an aborted transaction")


# ── Entry point ───────────────────────────────────────────────────────────────

def main() -> None:
    print("=" * 60)
    print("  DCI Nanobot Camp Uplink — Seed Script")
    print("=" * 60)
    print(f"  Broker:          {BOOTSTRAP}")
    print(f"  Schema Registry: {SCHEMA_REGISTRY}")
    print(f"  XOR key:         {XOR_KEY.hex()}")
    print()

    wait_for_broker()
    wait_for_schema_registry()

    admin = KafkaAdminClient(bootstrap_servers=BOOTSTRAP)
    print("Creating topics ...")
    create_topics(admin)
    admin.close()

    producer = KafkaProducer(bootstrap_servers=BOOTSTRAP)
    print("Seeding messages ...")
    seed_broadcast(producer)
    seed_iot_status(producer)
    seed_xor_challenge(producer)
    seed_deadrop_challenge(producer)
    seed_offset_metadata_challenge(producer)
    seed_schema_challenge(producer)
    producer.close()

    # Challenge A uses its own confluent-kafka transactional producer.
    seed_transaction_challenge()

    print()
    print("=" * 60)
    print("  Seed complete — broker ready for challenges")
    print("=" * 60)


if __name__ == "__main__":
    main()
