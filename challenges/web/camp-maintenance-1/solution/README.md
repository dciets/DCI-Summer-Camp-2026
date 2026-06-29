# [Camp Maintenance] Signal Brut

> ⚠️ **Event note:** during the event an infrastructure limitation left
> the broker advertising `localhost` (not intentional), so clients were redirected to your own
> machine and the SASL handshake failed. Forward the port to your team's
> instance, then run the solve script against its default `localhost:19092`:
>
> ```bash
> socat TCP-LISTEN:19092,fork,reuseaddr TCP:<your-instance-url>:19092
> ```

## Write-up

This is the entry-level challenge  it gets you onto the Kafka stack.

The dashboard renders a tidy view of each device, but its own page source
admits it is hiding something:

```html
<!-- Note: this dashboard renders selected fields only  raw messages contain
            additional device metadata not shown here. -->
```

The page source also leaks the broker address and the technician credentials:

```html
<!-- Kafka broker   : <host>:19092 -->
<!-- Accès technicien: utilisateur=player  mot de passe=camp2026 -->
```

The dashboard's `/events` stream only forwards the fields it draws, so the
hidden metadata never reaches the browser. To see it you must consume the
topic **directly from Kafka**.

### 1. Connect and consume

The external listener requires SASL/SCRAM-SHA-256. Consume `camp.iot.status`
from the beginning:

```
rpk topic consume camp.iot.status --offset start
```

```json
{"unit": "WEATHER-STN-01", "ts": 1777822386, "status": "OK",
 "temp_c": 23.1, "humidity_pct": 66, "wind_kph": 5.3,
 "calibration_id": "DCI{...}"}
```

### 2. Read the hidden field

Every `WEATHER-STN-01` message carries a `calibration_id` field that the
dashboard never renders. That field is the flag.

The full attack is in [`solve_signal.py`](solve_signal.py):

```
pip install kafka-python-ng
python solve_signal.py <broker> player camp2026
```

## Flag

`DCI{L3R4wP4rl3Pl1sFort_a3f7c291e85d}`
