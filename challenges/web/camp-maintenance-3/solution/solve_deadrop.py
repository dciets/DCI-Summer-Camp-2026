#!/usr/bin/env python3
"""
Solution — Challenge 2: Couche d'oubli
Recover a message hidden by committing a consumer group offset to the end.

The maintenance-bot committed its offset past the classified message. Using
that same group, Kafka picks up from the committed offset (end of topic) and
yields nothing. The fix: join the maintenance-bot group but explicitly seek
partition 0 back to offset 0 before consuming.

Note: arbitrary group names are blocked by ACL. Allowed groups are the planted
  maintenance-bot / camp-dashboard / nanobot-relay names, plus any group whose
  name starts with 'solver-' or 'player-'.

Usage:
  pip install kafka-python-ng
  python solve_deadrop.py [broker] [username] [password]
  (defaults: localhost:19092, player, camp2026)
"""

import json
import sys

from kafka import KafkaConsumer, TopicPartition

BROKER   = sys.argv[1] if len(sys.argv) > 1 else "localhost:19092"
USER     = sys.argv[2] if len(sys.argv) > 2 else "player"
PASSWORD = sys.argv[3] if len(sys.argv) > 3 else "camp2026"

_SASL = dict(
    security_protocol="SASL_PLAINTEXT",
    sasl_mechanism="SCRAM-SHA-256",
    sasl_plain_username=USER,
    sasl_plain_password=PASSWORD,
)


def main() -> None:
    print(f"[*] Connecting to {BROKER} as '{USER}'")
    print("[*] Demonstrating the trap: maintenance-bot group sees nothing by default ...")

    trap_consumer = KafkaConsumer(
        bootstrap_servers=BROKER,
        group_id="maintenance-bot",
        enable_auto_commit=False,
        consumer_timeout_ms=3_000,
        **_SASL,
    )
    tp = TopicPartition("camp.maintenance.log", 0)
    trap_consumer.assign([tp])
    trap_consumer.poll(timeout_ms=1_000)   # join group coordinator
    committed = trap_consumer.committed(tp)
    print(f"    maintenance-bot committed offset: {committed} — starts there, misses everything before")
    trap_consumer.close()

    print("\n[*] Seeking to offset 0 within maintenance-bot group ...")
    consumer = KafkaConsumer(
        bootstrap_servers=BROKER,
        group_id="solver-2-deadrop",
        enable_auto_commit=False,
        consumer_timeout_ms=5_000,
        value_deserializer=lambda v: json.loads(v),
        **_SASL,
    )
    consumer.assign([tp])
    consumer.seek(tp, 0)   # bypass the committed offset — read from the beginning

    for msg in consumer:
        data = msg.value
        print(f"\n  [offset={msg.offset}] {json.dumps(data, indent=2)}")

        if data.get("level") == "CLASSIFIED" and "payload" in data:
            print(f"\n[FLAG] {data['payload']}")
            break

    consumer.close()


if __name__ == "__main__":
    main()
