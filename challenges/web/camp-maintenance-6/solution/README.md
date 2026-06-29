# [Camp Maintenance] Signal fantôme

> ⚠️ **Event note:** during the event an infrastructure limitation left
> the broker advertising `localhost` (not intentional), so clients were redirected to your own
> machine and the SASL handshake failed. Forward the port to your team's
> instance, then run the solve script against its default `localhost:19092`:
>
> ```bash
> socat TCP-LISTEN:19092,fork,reuseaddr TCP:<your-instance-url>:19092
> ```

## Write-up

The maintenance log says the relay's batch uplink was **rolled back**. In
Kafka, a rolled-back (aborted) transaction does **not** erase anything: the
records were already appended to the partition. Kafka writes an *abort marker*
after them, and consumers decide whether to honour it.

That decision is the consumer's **`isolation.level`**:

- `read_committed`  skips records belonging to aborted (and still-open)
  transactions. This is what the dashboard uses, so it sees nothing unusual.
- `read_uncommitted`  returns every record, aborted ones included.

### 1. Read the topic  twice

Consume `camp.nanobot.tx` once at each isolation level:

```
rpk topic consume camp.nanobot.tx --offset start                    # default
rpk topic consume camp.nanobot.tx --offset start --read-committed   # committed only
```

Or with a client (`confluent-kafka` exposes `isolation.level`):

```python
Consumer({..., "isolation.level": "read_committed"})
Consumer({..., "isolation.level": "read_uncommitted"})
```

Every record looks the same  `unit`, `ts`, `seq`, `status`, and a `cal` field
of random-looking hex. You cannot eyeball which ones are the flag.

### 2. Diff the two views

The records the **read_uncommitted** view has but the **read_committed** view
does not are exactly the aborted transaction. Match them by offset:

```python
aborted = sorted(set(uncommitted_offsets) - set(committed_offsets))
```

### 3. Reassemble

The flag was split across the `cal` fields of the aborted records.
Concatenate them in offset order (= production order) and hex-decode:

```python
flag = bytes.fromhex("".join(uncommitted[o]["cal"] for o in aborted)).decode()
```

The full attack is in [`solve_transaction.py`](solve_transaction.py):

```
pip install confluent-kafka
python solve_transaction.py <broker> player camp2026
```

## Flag

`DCI{Tr4ns4cti0nF4nt0m3_9d51e0a7c3b8}`
