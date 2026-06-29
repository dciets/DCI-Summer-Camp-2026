# [Camp Maintenance] Veille de nuit

> ⚠️ **Event note:** during the event an infrastructure limitation left
> the broker advertising `localhost` (not intentional), so clients were redirected to your own
> machine and the SASL handshake failed. Forward the port to your team's
> instance, then run the solve script against its default `localhost:19092`:
>
> ```bash
> socat TCP-LISTEN:19092,fork,reuseaddr TCP:<your-instance-url>:19092
> ```

## Write-up

The maintenance bot's own log claims it "cleansed" `camp.maintenance.log`:

> *"consumer offset advanced to latest  classified log cleansed"*

That is not a deletion. A Kafka topic is an append-only log; committing a
consumer-group offset only moves **that group's bookmark**. Every record is
still on the broker.

### 1. See the trap

Connect with the `maintenance-bot` group and you start at its committed
offset  the end of the topic  so history is invisible:

```
rpk group describe maintenance-bot
# committed offset == log-end offset → nothing "new" to read
```

A naive `rpk topic consume camp.maintenance.log` (reads from latest) only
shows the live stream produced by the long-running logger service.

### 2. Read from the beginning

Offsets are group-local; the data never moved. Read partition 0 from
offset 0. Either start a *fresh* group from the earliest offset, or assign
the partition directly and seek:

```
rpk topic consume camp.maintenance.log --offset start --num 1
```

```
{"level": "CLASSIFIED", "ts": ..., "source": "nanobot-relay",
 "msg": "CARRIER_INITIALIZED", "payload": "DCI{...}",
 "note": "nanobot swarm activated on camp IoT backbone"}
```

The record at **offset 0** has `level: CLASSIFIED` and the flag in its
`payload` field.

> Arbitrary consumer-group names are rejected by ACL. Use a `solver-*` or
> `player-*` group, or `assign()` the partition without joining a group.

The full attack is in [`solve_deadrop.py`](solve_deadrop.py):

```
pip install kafka-python-ng
python solve_deadrop.py <broker> player camp2026
```

## Flag

`DCI{K4fk4G4rd3T0ut_c48a1b7e3f20}`
