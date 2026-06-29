# [Camp Maintenance] Fréquences parasites

> ⚠️ **Event note:** during the event an infrastructure limitation left
> the broker advertising `localhost` (not intentional), so clients were redirected to your own
> machine and the SASL handshake failed. Forward the port to your team's
> instance, then run the solve script against its default `localhost:19092`:
>
> ```bash
> socat TCP-LISTEN:19092,fork,reuseaddr TCP:<your-instance-url>:19092
> ```

## Write-up

This challenge is where you start talking to Kafka directly. The dashboard
exposes the broker address and the technician credentials in its page source:

```
Kafka : <provisioned_address>.ctf.dciets.org:19092

<!-- Accès technicien: utilisateur=player  mot de passe=camp2026 -->
```

The external listener requires **SASL/SCRAM-SHA-256**. Any Kafka client or CLI
works  this write-up uses the Redpanda CLI (`rpk`).

### 1. Connect

```yml
# redpanda.yml
kafka_api:
  sasl:
    user: player
    password: camp2026
  brokers:
    - localhost:19092
```

```
rpk profile create --from-profile redpanda.yml
rpk topic list

NAME                  PARTITIONS  REPLICAS
camp.broadcast        3           1
camp.iot.ack          1           1
camp.iot.commands     1           1
camp.iot.status       3           1
camp.iot.uplink       1           1
camp.maintenance.log  1           1
```

### 2. Read the two command topics

`camp.iot.commands` carries XOR-encrypted device commands; `camp.iot.ack`
carries the plaintext acknowledgements devices echo back:

```
rpk topic consume camp.iot.commands --offset start --num 20
{"unit": "LAMP-N-01", "ts": ..., "enc": "3f1a...e2"}   # 64-byte hex ciphertext
...
{"unit": "NB-DIRECTOR-0", "ts": ..., "enc": "a90c...77"}

rpk topic consume camp.iot.ack --offset start --num 20
{"unit": "LAMP-N-01", "ts": ..., "ack": "434d443a...00"}   # 64-byte hex plaintext
```

Two observations:

- Every command is a 64-byte block. The plaintext (`ack`) for a known unit and
  the ciphertext (`enc`) for the same unit are a **known-plaintext pair**.
- `NB-DIRECTOR-0` receives a command but **never sends an ACK**  it is not a
  camp device.

### 3. Recover the XOR key

Commands are XOR-encrypted with a 16-byte repeating key. With a known
plaintext/ciphertext pair, the key is `plaintext XOR ciphertext`:

```python
key = bytes(pt[i] ^ ct[i] for i in range(16))   # 16 bytes is enough
```

### 4. Decrypt the nanobot's command

`NB-DIRECTOR-0` has a command but no ACK. Decrypt its `enc` block with the
recovered key. The plaintext format is `CMD:<unit>:<instruction>`, and the
instruction field is the flag.

The full attack is in [`solve_xor.py`](solve_xor.py):

```
pip install kafka-python-ng
python solve_xor.py <broker> player camp2026
```

## Flag

`DCI{L3Cl41rTr4hitL3Chiffr3_b92e410df736}`
