#!/usr/bin/env python3
"""
Solution — Challenge A: Transaction fantôme
Recover a flag fragmented across the records of an aborted Kafka transaction.

The relay wrote the flag fragments to camp.nanobot.tx inside a transaction,
then aborted it. Aborted records are NOT removed — they stay on the partition.
A consumer with isolation.level=read_committed silently skips them; one with
read_uncommitted returns them.

Every record carries a 'cal' field of random-looking hex, so the aborted
records cannot be spotted by content. The trick: read the topic at BOTH
isolation levels. Records present only in the read_uncommitted view are the
aborted transaction. Concatenate their 'cal' fields in offset order and
hex-decode → the flag.

Usage:
  pip install confluent-kafka
  python solve_transaction.py [broker] [username] [password]
  (defaults: localhost:19092, player, camp2026)
"""

import json
import sys
import time

from confluent_kafka import Consumer, KafkaError

BROKER   = sys.argv[1] if len(sys.argv) > 1 else "localhost:19092"
USER     = sys.argv[2] if len(sys.argv) > 2 else "player"
PASSWORD = sys.argv[3] if len(sys.argv) > 3 else "camp2026"

TOPIC = "camp.nanobot.tx"


def read(isolation: str) -> dict[int, dict]:
    """Consume the whole topic at the given isolation level → {offset: record}."""
    consumer = Consumer({
        "bootstrap.servers":   BROKER,
        "group.id":            f"solver-A-{isolation.replace('_', '-')}",
        "auto.offset.reset":   "earliest",
        "enable.auto.commit":  False,
        "isolation.level":     isolation,
        "enable.partition.eof": True,
        "security.protocol":   "SASL_PLAINTEXT",
        "sasl.mechanism":      "SCRAM-SHA-256",
        "sasl.username":       USER,
        "sasl.password":       PASSWORD,
    })
    consumer.subscribe([TOPIC])

    records: dict[int, dict] = {}
    eof = False
    deadline = time.time() + 30
    while not eof and time.time() < deadline:
        msg = consumer.poll(2.0)
        if msg is None:
            continue
        if msg.error():
            if msg.error().code() == KafkaError._PARTITION_EOF:
                eof = True
            continue
        records[msg.offset()] = json.loads(msg.value())

    consumer.close()
    return records


def main() -> None:
    print(f"[*] Broker: {BROKER} (as '{USER}')")

    print("[*] Reading camp.nanobot.tx with isolation.level=read_committed ...")
    committed = read("read_committed")
    print(f"    {len(committed)} committed records")

    print("[*] Reading camp.nanobot.tx with isolation.level=read_uncommitted ...")
    uncommitted = read("read_uncommitted")
    print(f"    {len(uncommitted)} records total (committed + aborted)")

    # Offsets seen only by read_uncommitted are the aborted transaction.
    aborted = sorted(set(uncommitted) - set(committed))
    print(f"\n[!] Aborted-transaction record offsets: {aborted}")

    fragments = [uncommitted[o]["cal"] for o in aborted]
    print(f"    cal fragments (offset order): {fragments}")

    flag = bytes.fromhex("".join(fragments)).decode("utf-8", "replace")
    print(f"\n[FLAG] {flag}")


if __name__ == "__main__":
    main()
