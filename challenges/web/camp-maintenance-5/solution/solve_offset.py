#!/usr/bin/env python3
"""
Solution — Challenge B: L'offset se souvient
Recover a flag hidden in committed consumer-group offset metadata.

A Kafka consumer-group offset is more than a number: each committed offset can
carry an arbitrary 'metadata' string (OffsetAndMetadata.metadata). The
'nanobot-relay' group committed offsets on camp.nanobot.relay and wrote the
flag into the metadata of one partition. The flag is in NO topic record — it
only exists as offset metadata.

The fix: fetch the group's committed offsets and read the metadata field.

Note: arbitrary group names are blocked by ACL, but reading the metadata of
the existing 'nanobot-relay' group only needs DESCRIBE, which 'player' has.

Usage:
  pip install kafka-python-ng
  python solve_offset.py [broker] [username] [password]
  (defaults: localhost:19092, player, camp2026)
"""

import sys

from kafka import KafkaAdminClient

BROKER   = sys.argv[1] if len(sys.argv) > 1 else "localhost:19092"
USER     = sys.argv[2] if len(sys.argv) > 2 else "player"
PASSWORD = sys.argv[3] if len(sys.argv) > 3 else "camp2026"

GROUP = "nanobot-relay"

_SASL = dict(
    security_protocol="SASL_PLAINTEXT",
    sasl_mechanism="SCRAM-SHA-256",
    sasl_plain_username=USER,
    sasl_plain_password=PASSWORD,
)


def main() -> None:
    print(f"[*] Connecting to {BROKER} as '{USER}'")
    admin = KafkaAdminClient(bootstrap_servers=BROKER, **_SASL)

    print(f"[*] Fetching committed offsets for group '{GROUP}' ...")
    offsets = admin.list_consumer_group_offsets(GROUP)

    if not offsets:
        print("[-] No committed offsets — is the seed finished?")
        admin.close()
        sys.exit(1)

    flag = None
    for tp, om in sorted(offsets.items(), key=lambda kv: (kv[0].topic, kv[0].partition)):
        meta = om.metadata or ""
        print(f"  {tp.topic} [p{tp.partition}]  offset={om.offset}  metadata={meta!r}")
        if meta.startswith("DCI{"):
            flag = meta

    admin.close()

    if flag:
        print(f"\n[FLAG] {flag}")
    else:
        print("\n[-] No flag found in offset metadata")


if __name__ == "__main__":
    main()
