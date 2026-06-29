#!/usr/bin/env python3
"""
Solution — Challenge 1: Fréquences parasites
Known-plaintext XOR attack on camp.iot.commands

The camp's IoT command channel uses XOR encryption with a 16-byte repeating key.
Regular devices acknowledge their commands in plaintext on camp.iot.ack.
One unit (NB-DIRECTOR-0) receives commands but never ACKs — it's not a camp device.

Attack:
  1. Find any unit present in both camp.iot.commands and camp.iot.ack.
  2. XOR first 16 bytes of plaintext (ack) against ciphertext (command) → key.
  3. Find NB-DIRECTOR-0 in commands (no matching ack) → decrypt → flag.

Usage:
  pip install kafka-python-ng
  python solve_xor.py [broker] [username] [password]
  (defaults: localhost:19092, player, camp2026)
"""

import json
import sys

from kafka import KafkaConsumer

BROKER   = sys.argv[1] if len(sys.argv) > 1 else "localhost:19092"
USER     = sys.argv[2] if len(sys.argv) > 2 else "player"
PASSWORD = sys.argv[3] if len(sys.argv) > 3 else "camp2026"
BLOCK = 64  # command block size in bytes (same as seed.py COMMAND_BLOCK_SIZE)

_SASL = dict(
    security_protocol="SASL_PLAINTEXT",
    sasl_mechanism="SCRAM-SHA-256",
    sasl_plain_username=USER,
    sasl_plain_password=PASSWORD,
)


def consume_all(topic: str, group: str) -> list[dict]:
    consumer = KafkaConsumer(
        topic,
        bootstrap_servers=BROKER,
        auto_offset_reset="earliest",
        enable_auto_commit=False,
        group_id=group,
        consumer_timeout_ms=6_000,
        value_deserializer=lambda v: json.loads(v),
        **_SASL,
    )
    records = [msg.value for msg in consumer]
    consumer.close()
    return records


def main() -> None:
    print(f"[*] Connecting to {BROKER}")

    print("[*] Consuming camp.iot.commands ...")
    cmd_records = consume_all("camp.iot.commands", "solver-1-cmds")
    commands: dict[str, str] = {r["unit"]: r["enc"] for r in cmd_records}
    print(f"    Units with commands: {sorted(commands)}")

    print("[*] Consuming camp.iot.ack ...")
    ack_records = consume_all("camp.iot.ack", "solver-1-acks")
    acks: dict[str, str] = {r["unit"]: r["ack"] for r in ack_records}
    print(f"    Units with ACKs:     {sorted(acks)}")

    # ── Step 1: recover XOR key from any known-plaintext pair ──────────────
    xor_key: bytes | None = None
    for unit, ack_hex in acks.items():
        if unit not in commands:
            continue
        pt = bytes.fromhex(ack_hex)
        ct = bytes.fromhex(commands[unit])
        # Key repeats every 16 bytes; first 16 bytes of known plaintext is enough
        xor_key = bytes(pt[i] ^ ct[i] for i in range(16))
        print(f"[+] XOR key recovered from '{unit}': {xor_key.hex()}")
        break

    if xor_key is None:
        print("[-] No known-plaintext pair found — aborting")
        sys.exit(1)

    # ── Step 2: find units with commands but no ACK ─────────────────────────
    silent = [u for u in commands if u not in acks]
    print(f"\n[!] Units with commands but no ACK: {silent}")

    # ── Step 3: decrypt ─────────────────────────────────────────────────────
    for unit in silent:
        ct = bytes.fromhex(commands[unit])
        pt = bytes(ct[i] ^ xor_key[i % 16] for i in range(len(ct)))
        decoded = pt.rstrip(b"\x00").decode("utf-8", errors="replace")
        print(f"\n[+] Decrypted command for '{unit}':")
        print(f"    {decoded}")

        # Format: CMD:<unit_id>:<instruction>
        parts = decoded.split(":", 2)
        if len(parts) == 3 and parts[2].startswith("DCI{"):
            print(f"\n[FLAG] {parts[2]}")


if __name__ == "__main__":
    main()
