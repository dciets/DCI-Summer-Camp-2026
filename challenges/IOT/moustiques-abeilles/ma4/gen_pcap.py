#!/usr/bin/env python3
import base64
import json
import random
import struct
from scapy.all import *
from scapy.layers.inet import IP, TCP

random.seed(42)

# ============================================================
# Encodage : base64 puis ROT13 sur le résultat
# Les chiffres et +/= ne sont pas affectés par ROT13
# ============================================================

def rot13(s):
    result = []
    for c in s:
        if 'a' <= c <= 'z':
            result.append(chr((ord(c) - ord('a') + 13) % 26 + ord('a')))
        elif 'A' <= c <= 'Z':
            result.append(chr((ord(c) - ord('A') + 13) % 26 + ord('A')))
        else:
            result.append(c)
    return "".join(result)

def encode(data: bytes) -> str:
    return rot13(base64.b64encode(data).decode())

def decode(s: str) -> bytes:
    return base64.b64decode(rot13(s))

# Vérification
test = b'{"cmd":"FLAG","data":"DCI{test}"}'
assert decode(encode(test)) == test
print(f"[OK] base64+ROT13 validé")
print(f"     Original : {test.decode()}")
b64_only = base64.b64encode(test).decode()
final    = rot13(b64_only)
print(f"     base64   : {b64_only}")
print(f"     +ROT13   : {final}")

# ============================================================
# Helpers MQTT raw
# ============================================================

def mqtt_publish(topic: str, payload: str) -> bytes:
    topic_bytes = topic.encode()
    payload_bytes = payload.encode()
    variable_header = struct.pack("!H", len(topic_bytes)) + topic_bytes
    remaining = variable_header + payload_bytes
    rem_len = len(remaining)
    rem_bytes = bytes([rem_len]) if rem_len < 128 else bytes([0x80 | (rem_len & 0x7f), rem_len >> 7])
    return bytes([0x30]) + rem_bytes + remaining

def mqtt_connect(client_id: str) -> bytes:
    proto = b"\x00\x04MQTT\x04\x02\x00\x3c"
    cid = client_id.encode()
    payload = struct.pack("!H", len(cid)) + cid
    remaining = proto + payload
    return bytes([0x10, len(remaining)]) + remaining

def make_pkt(src_ip, dst_ip, sport, dport, raw, t):
    pkt = IP(src=src_ip, dst=dst_ip) / TCP(sport=sport, dport=dport, flags="PA") / Raw(load=raw)
    pkt.time = t
    return pkt

# ============================================================
# IPs fictives
# ============================================================
BROKER_IP   = "10.0.1.42"
NODERED_IP  = "10.0.1.10"
NANOBOT_IP  = "10.0.1.99"
BROKER_PORT = 1883
BASE_TIME   = 1752019200.0

packets = []
t = BASE_TIME

# ============================================================
# Phase 1 — Trafic MQTT normal
# ============================================================
packets.append(make_pkt(NODERED_IP, BROKER_IP, 55234, BROKER_PORT, mqtt_connect("nodered-camp"), t))
t += 0.15

normal = [
    ("camp/cafetiere/ping",         '{"reservoir_ok":true,"chauffe":false}'),
    ("camp/meteo/actuelle",         '{"temp_c":24,"humidite":71,"conditions":"ensoleille"}'),
    ("camp/cloture/capteurs/nord",  '{"tension_v":220,"anomalie":false}'),
    ("camp/portes/entree/acces",    '{"moniteur":"Beatrice Laroche","acces":"autorise"}'),
    ("camp/cloture/capteurs/sud",   '{"tension_v":219,"anomalie":false}'),
    ("camp/reseau/stats",           '{"clients":17,"bande_passante_mbps":45}'),
    ("camp/chalets/a/temperature",  '{"temp_c":23,"ventilateur":false}'),
    ("camp/portes/chalet_a/acces",  '{"moniteur":"Felix Surprenant","acces":"autorise"}'),
    ("camp/cloture/capteurs/est",   '{"tension_v":221,"anomalie":false}'),
    ("camp/cuisine/menu_jour",      '{"dejeuner":"crepes","diner":"spaghetti"}'),
    ("camp/chalets/b/temperature",  '{"temp_c":22,"ventilateur":false}'),
    ("camp/cafetiere/ping",         '{"reservoir_ok":true,"chauffe":false}'),
    ("camp/cloture/capteurs/ouest", '{"tension_v":220,"anomalie":false}'),
    ("camp/reseau/stats",           '{"clients":15,"bande_passante_mbps":42}'),
    ("camp/portes/cuisine/acces",   '{"moniteur":"Marie-Claude Potvin","acces":"autorise"}'),
    ("camp/meteo/actuelle",         '{"temp_c":25,"humidite":69,"conditions":"ensoleille"}'),
    ("camp/chalets/c/temperature",  '{"temp_c":24,"ventilateur":false}'),
    ("camp/activites/planning",     '{"matin":"canot","apres_midi":"tir_a_arc"}'),
    ("camp/cloture/capteurs/sud",   '{"tension_v":218,"anomalie":false}'),
    ("camp/alertes/faune",          '{"type":"insectes","zone":"perimetre_nord","niveau":"inhabituel"}'),
]

for topic, payload in normal:
    packets.append(make_pkt(NODERED_IP, BROKER_IP, random.randint(50000,60000), BROKER_PORT, mqtt_publish(topic, payload), t))
    t += random.uniform(0.8, 3.5)

# ============================================================
# Phase 2 — Paquets nanobot (base64 + ROT13)
# ============================================================
nanobot_msgs = [
    {"seq": 1, "cmd": "PING",    "data": "init"},
    {"seq": 2, "cmd": "STATUS",  "data": "nominal"},
    {"seq": 3, "cmd": "STATUS",  "data": "nominal"},
    {"seq": 4, "cmd": "PAYLOAD", "data": "SECTEUR-NORD-7749"},
    {"seq": 5, "cmd": "FLAG",    "data": "DCI{n4n0b0t_pr0t0c0l_r3vers3d-jC7AIE6k}"},
]

t += random.uniform(3.0, 6.0)

for msg in nanobot_msgs:
    encoded = encode(json.dumps(msg).encode())
    packets.append(make_pkt(NANOBOT_IP, BROKER_IP, 44444, BROKER_PORT, mqtt_publish("camp/sys/nb", encoded), t))
    t += random.uniform(1.5, 4.0)
    if msg["seq"] < 5:
        noise = random.choice(normal[:8])
        packets.append(make_pkt(NODERED_IP, BROKER_IP, random.randint(50000,60000), BROKER_PORT, mqtt_publish(noise[0], noise[1]), t))
        t += random.uniform(0.5, 1.5)

# ============================================================
# Phase 3 — Trafic normal après
# ============================================================
after = [
    ("camp/cloture/capteurs/est",  '{"tension_v":219,"anomalie":false}'),
    ("camp/portes/entree/acces",   '{"moniteur":"Jordan Beauchemin","acces":"autorise"}'),
    ("camp/cafetiere/ping",        '{"reservoir_ok":true,"chauffe":false}'),
    ("camp/meteo/actuelle",        '{"temp_c":26,"humidite":67,"conditions":"ensoleille"}'),
    ("camp/reseau/stats",          '{"clients":19,"bande_passante_mbps":48}'),
    ("camp/cloture/capteurs/nord", '{"tension_v":221,"anomalie":false}'),
]

for topic, payload in after:
    packets.append(make_pkt(NODERED_IP, BROKER_IP, random.randint(50000,60000), BROKER_PORT, mqtt_publish(topic, payload), t))
    t += random.uniform(0.8, 3.0)

wrpcap("./insectes.pcap", packets)
print(f"\n[OK] PCAP écrit : {len(packets)} paquets")
print(f"\n[EXEMPLE] seq 5 encodé :")
print(f"  {encode(json.dumps(nanobot_msgs[4]).encode())}")