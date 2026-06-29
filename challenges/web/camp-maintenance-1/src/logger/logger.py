#!/usr/bin/env python3
"""
Long-running maintenance logger.
Appends routine entries to camp.maintenance.log every ~30 seconds so that
a default 'rpk topic consume' (which reads from latest) only shows the live
stream — the classified message at offset 0 is naturally buried.
"""
import json
import os
import random
import time

from kafka import KafkaProducer

BOOTSTRAP = os.environ.get("KAFKA_BOOTSTRAP", "localhost:9092")
INTERVAL  = int(os.environ.get("LOG_INTERVAL_S", "30"))

_MESSAGES = [
    ("INFO",  "maintenance-bot",  "scheduled log rotation complete"),
    ("INFO",  "maintenance-bot",  "pool robot cycle log archived"),
    ("INFO",  "maintenance-bot",  "lamp brightness audit complete — 12 units nominal"),
    ("INFO",  "maintenance-bot",  "irrigation schedule backed up"),
    ("WARN",  "maintenance-bot",  "weather station heartbeat delayed — auto-resolved"),
    ("INFO",  "maintenance-bot",  "gate access log rotated"),
    ("INFO",  "camp-central",     "camp systems nominal"),
    ("INFO",  "camp-central",     "pool status confirmed operational"),
    ("INFO",  "maintenance-bot",  "lamp-N zone brightness audit passed"),
    ("INFO",  "maintenance-bot",  "routine maintenance complete, all subsystems nominal"),
    ("INFO",  "maintenance-bot",  "access gate self-test passed"),
    ("INFO",  "camp-central",     "irrigation cycle completed without anomaly"),
    ("WARN",  "maintenance-bot",  "pool robot idle timeout — reset initiated"),
    ("INFO",  "maintenance-bot",  "weather station calibration verified"),
]

def main() -> None:
    print(f"[logger] Starting — broker={BOOTSTRAP}, interval={INTERVAL}s")
    producer = KafkaProducer(bootstrap_servers=BOOTSTRAP)
    while True:
        level, source, msg = random.choice(_MESSAGES)
        entry = {
            "level":  level,
            "ts":     int(time.time()),
            "source": source,
            "msg":    msg,
        }
        producer.send("camp.maintenance.log", value=json.dumps(entry).encode())
        producer.flush()
        time.sleep(INTERVAL + random.randint(-5, 5))

if __name__ == "__main__":
    main()
