#!/usr/bin/env python3
"""
Solution — Challenge 3: Exfiltration binaire
Detect Confluent Avro wire format, enumerate Schema Registry, decode hidden field.

Messages on camp.iot.uplink use the Confluent wire format:
  0x00            — magic byte (1 byte)
  schema_id       — big-endian uint32 (4 bytes)
  avro payload    — remainder

Schema v1 has 3 fields (device_id, status, battery_pct).
Schema v2 adds a 4th field: classified_payload.
The official dashboard only deserializes v1 — the extra field is silently lost.
One message was produced with schema v2 and contains the flag.

Usage:
  pip install kafka-python-ng fastavro requests
  python solve_schema.py [broker] [schema_registry_url] [username] [password]
  (defaults: localhost:19092, http://localhost:18081, player, camp2026)
"""

import io
import json
import struct
import sys

import fastavro
import requests
from kafka import KafkaConsumer

BROKER     = sys.argv[1] if len(sys.argv) > 1 else "localhost:19092"
SCHEMA_REG = sys.argv[2] if len(sys.argv) > 2 else "http://localhost:18081"
USER       = sys.argv[3] if len(sys.argv) > 3 else "player"
PASSWORD   = sys.argv[4] if len(sys.argv) > 4 else "camp2026"

_SASL = dict(
    security_protocol="SASL_PLAINTEXT",
    sasl_mechanism="SCRAM-SHA-256",
    sasl_plain_username=USER,
    sasl_plain_password=PASSWORD,
)


def fetch_schema(subject: str, version: int | str) -> tuple[int, dict]:
    """Return (schema_id, parsed_schema_dict) for a given subject + version."""
    resp = requests.get(
        f"{SCHEMA_REG}/subjects/{subject}/versions/{version}",
        timeout=10,
    )
    resp.raise_for_status()
    info = resp.json()
    return info["id"], json.loads(info["schema"])


def main() -> None:
    print(f"[*] Broker:          {BROKER} (as '{USER}')")
    print(f"[*] Schema Registry: {SCHEMA_REG}")

    # ── Step 1: enumerate subjects and versions ────────────────────────────
    print("\n[*] Enumerating Schema Registry ...")
    subjects = requests.get(f"{SCHEMA_REG}/subjects", timeout=10).json()
    print(f"    Subjects: {subjects}")

    target = "camp.iot.uplink-value"
    versions = requests.get(f"{SCHEMA_REG}/subjects/{target}/versions", timeout=10).json()
    print(f"    Versions for '{target}': {versions}")

    # ── Step 2: fetch all schema versions and index by schema ID ──────────
    schemas: dict[int, dict] = {}
    for v in versions:
        sid, schema = fetch_schema(target, v)
        field_names = [f["name"] for f in schema["fields"]]
        print(f"    Schema ID={sid} (version {v}): fields={field_names}")
        schemas[sid] = schema

    # ── Step 3: consume uplink messages ────────────────────────────────────
    print("\n[*] Consuming camp.iot.uplink ...")
    consumer = KafkaConsumer(
        "camp.iot.uplink",
        bootstrap_servers=BROKER,
        auto_offset_reset="earliest",
        enable_auto_commit=False,
        group_id="solver-3-schema",
        consumer_timeout_ms=6_000,
        **_SASL,
    )

    for msg in consumer:
        raw: bytes = msg.value
        if len(raw) < 5 or raw[0] != 0x00:
            print(f"  [offset={msg.offset}] Unexpected format, skipping")
            continue

        schema_id = struct.unpack(">I", raw[1:5])[0]
        avro_payload = raw[5:]

        if schema_id not in schemas:
            print(f"  [offset={msg.offset}] Unknown schema ID {schema_id}, skipping")
            continue

        schema = schemas[schema_id]
        parsed = fastavro.parse_schema(schema)
        record = fastavro.schemaless_reader(io.BytesIO(avro_payload), parsed)

        classified = record.get("classified_payload")
        marker = "  ← FLAG HERE" if classified else ""
        print(f"  [offset={msg.offset}] schema_id={schema_id} | {record}{marker}")

        if classified and str(classified).startswith("DCI{"):
            print(f"\n[FLAG] {classified}")

    consumer.close()


if __name__ == "__main__":
    main()
