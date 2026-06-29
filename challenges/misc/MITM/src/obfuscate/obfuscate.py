
import sys



raw_bytes = open(sys.argv[1], "rb").read()
if len(raw_bytes) % 256 != 0:
    raw_bytes += b'\x00' * (256 - len(raw_bytes) % 256)
new_bytes = bytearray()
for i in range(0, len(raw_bytes), 16):
    chunk = raw_bytes[i : i + 16]
    new_chunk = bytearray()
    for b in chunk:
        new_chunk.append(b ^ 0x8A)
    
    new_bytes.extend(new_chunk[::-1])
    
for i in range(0, len(new_bytes), 32):
    chunk = new_bytes[i : i + 32]
    new_chunk = bytearray()
    for b in chunk:
        new_chunk.append(b ^ 0x35)
    
    new_bytes[i : i + 32] = new_chunk[::-1]
    
for i in range(0, len(new_bytes), 64):
    chunk = new_bytes[i : i + 64]
    new_chunk = bytearray()
    for b in chunk:
        new_chunk.append(b ^ 0xE8)
    
    new_bytes[i : i + 64] = new_chunk[::-1]
    
for i in range(0, len(new_bytes), 128):
    chunk = new_bytes[i : i + 128]
    new_chunk = bytearray()
    for b in chunk:
        new_chunk.append(b ^ 0x1F)
    
    new_bytes[i : i + 128] = new_chunk[::-1]
    
for i in range(0, len(new_bytes), 256):
    chunk = new_bytes[i : i + 256]
    new_chunk = bytearray()
    for b in chunk:
        new_chunk.append(b ^ 0xC3)
    
    new_bytes[i : i + 256] = new_chunk[::-1]


mask = bytes.fromhex("89b0a1f0467b31f0f4f52e1189b0869d7e05566228bf9be1243ee02510bbb8ecf4c53e7275c49236b3c328caf4e1e8babd9dbcf5d86d934d28d7ac7e43a582d8ac7f0d9d35d10d548ca061ca2094fe7751e4ae643d85e667046514a09cac821d1f0d5b8dd23a151bd52b981072df5d345c2bca6d7f0b094623458940ff484f48ba8729fff57e2dbc992e546686c9a46ec6f23e2424d3ff073e9e5c8200990d30989e91dea80d04d2efe8e460e6743700d4fdcc96dcbe0d579a4dc0f64877b6d8408ed5fd132c2433c70a9ad0bbb0206c91dbc9cc5e9113c928af74aa7c0bede29118cd8f5bfb10d8fbf93ad2f707cd8f7799f4d7e953a2177d37796142e31502")
for i in range(len(new_bytes)):
    new_bytes[i] ^= mask[i % len(mask)]
hex_string = new_bytes.hex()
open("obfuscated_payload.hex", "w").write(hex_string)
