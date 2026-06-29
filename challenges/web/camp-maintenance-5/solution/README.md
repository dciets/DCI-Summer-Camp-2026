# [Camp Maintenance] Empreinte

> ⚠️ **Event note:** during the event an infrastructure limitation left
> the broker advertising `localhost` (not intentional), so clients were redirected to your own
> machine and the SASL handshake failed. Forward the port to your team's
> instance, then run the solve script against its default `localhost:19092`:
>
> ```bash
> socat TCP-LISTEN:19092,fork,reuseaddr TCP:<your-instance-url>:19092
> ```

## Write-up

The relay owns no topic, and the flag is in no message. The hint is the
"bookmark" with a "note" scribbled beside it: a Kafka consumer's progress is a
**committed group offset**, and every committed offset can carry an arbitrary
**metadata string** (`OffsetAndMetadata.metadata`).

### 1. Find the group

```
rpk group list
GROUP
camp-dashboard
maintenance-bot
nanobot-relay
```

`rpk group describe nanobot-relay` shows the group committed offsets on
`camp.nanobot.relay`  but the offset *metadata* string is not in that table.

### 2. Read the offset metadata

Fetch the committed offsets with the OffsetFetch API. Each entry is an
`OffsetAndMetadata` with an `offset` **and** a `metadata` string:

```python
from kafka import KafkaAdminClient
admin = KafkaAdminClient(bootstrap_servers=BROKER, **sasl)
for tp, om in admin.list_consumer_group_offsets("nanobot-relay").items():
    print(tp, om.offset, repr(om.metadata))
```

```
camp.nanobot.relay p0  offset=6  metadata='checkpoint synced 03:14'
camp.nanobot.relay p1  offset=6  metadata='DCI{...}'
camp.nanobot.relay p2  offset=6  metadata='telemetry buffer flushed'
```

Partition 1's offset metadata is the flag. It was never stored in a topic 
only as a note beside a committed offset.

The full attack is in [`solve_offset.py`](solve_offset.py):

```
pip install kafka-python-ng
python solve_offset.py <broker> player camp2026
```

## Flag

`DCI{L0ffs3tS3S0uvi3nt_7b3e1c9af204}`
