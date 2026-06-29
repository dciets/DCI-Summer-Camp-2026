# [Camp Maintenance] Trame opaque

> ⚠️ **Event note:** during the event an infrastructure limitation left
> the broker advertising `localhost` (not intentional), so clients were redirected to your own
> machine and the SASL handshake failed. Forward the port to your team's
> instance, then run the solve script against its default `localhost:19092`:
>
> ```bash
> socat TCP-LISTEN:19092,fork,reuseaddr TCP:<your-instance-url>:19092
> ```

## Write-up

`camp.iot.uplink` carries binary messages. Capturing a few raw records shows
every one begins with byte `0x00` followed by 4 more bytes before the payload:

```
rpk topic consume camp.iot.uplink --offset start --num 5 --format '%v'
```

### 1. Recognise the wire format

`0x00` magic byte + 4-byte big-endian integer + Avro payload is the
**Confluent Schema Registry wire format**:

```
0x00            magic byte
schema_id       uint32, big-endian   (4 bytes)
avro payload    remainder  Avro binary, no embedded schema
```

The 4-byte integer is a **schema ID**  the payload can only be decoded with
the schema registered under that ID.

### 2. Enumerate the Schema Registry

The Schema Registry is the HTTP service on `${SCHEMA_PORT}` (read-only):

```
GET /subjects
  → ["camp.iot.uplink-value"]

GET /subjects/camp.iot.uplink-value/versions
  → [1, 2]

GET /subjects/camp.iot.uplink-value/versions/1
  → DeviceUplink v1: device_id, status, battery_pct

GET /subjects/camp.iot.uplink-value/versions/2
  → DeviceUplink v2: device_id, status, battery_pct, classified_payload
```

Schema **v2** adds a `classified_payload` field. The official dashboard only
understands v1, so it silently drops that field  it is never displayed.

### 3. Decode the v2 message

Consume `camp.iot.uplink`, read the 4-byte schema ID of each record, and
decode with the matching schema. Exactly one record uses the v2 schema ID
(`NB-DIRECTOR-0`); its `classified_payload` is the flag.

The full attack is in [`solve_schema.py`](solve_schema.py):

```
pip install kafka-python-ng fastavro requests
python solve_schema.py <broker> http://<host>:<schema_port> player camp2026
```

## Flag

`DCI{L3Sch3m4C4ch3T0ut_d05e92c81a4f}`
