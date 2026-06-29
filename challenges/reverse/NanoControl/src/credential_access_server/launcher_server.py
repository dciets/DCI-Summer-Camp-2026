#!/usr/bin/env python3

import struct
import time
from socket import socket
import sys
import os

random_value = 0

FLAG = os.getenv("FLAG", "DCI{fake_flag}").encode("utf-8")
SUPERUSER_TOKEN = os.getenv("SUPERUSER_TOKEN", "DCI{fake_token}").encode("utf-8")

print(f"[*] Server starting with FLAG: {FLAG}")
def libc_rand(seed, n=1):
    from ctypes import CDLL

    libc = CDLL("libc.so.6")
    libc.srand(seed)
    for _ in range(n - 1):
        libc.rand()
    return libc.rand()


def rol32(x, r):
    """Rotate left 32-bit value by r bits."""
    return ((x << r) | (x >> (32 - r))) & 0xFFFFFFFF


def ror32(x, r):
    """Rotate right 32-bit value by r bits."""
    return ((x >> r) | (x << (32 - r))) & 0xFFFFFFFF


def total_checksum(ts, random):
    """Calculate total checksum from timestamp and random."""
    print(f"[*] Calculating total checksum with timestamp: {ts} and random: {random}")
    a = (ts * 0x45D9F3B) & 0xFFFFFFFF
    b = (random * 0x27D4EB2D) & 0xFFFFFFFF
    c = rol32(ts, 7)
    d = ror32(random, 11)
    return a ^ b ^ c ^ d


def xor_with_mask(buf, mask):
    result = bytearray(buf)
    final_mask = 0
    for i in range(4):
        final_mask ^= mask[i]
    for i in range(len(result)):
        result[i] ^= mask[i % 4]
    for i in range(len(result)):
        result[i] ^= final_mask

    return bytes(result)


def validate_license(license_key_hex):
    try:
        license_key = bytes.fromhex(license_key_hex)
    except ValueError:
        print(f"[*] License key is not valid hex: {license_key_hex}")
        return False
    if len(license_key) != 18:
        print(f"[*] License key has incorrect length: {len(license_key)}")
        return False
    hi, lo = struct.unpack("<II", random_value)
    seed = (hi ^ lo) & 0xFFFFFFFF
    expected_random = libc_rand(seed)

    random_v = struct.pack("<I", expected_random)
    decoded_key = xor_with_mask(license_key, random_v)

    random_bytes = decoded_key[14:18]
    if random_bytes != random_v:
        print(f"[*] License key random value does not match expected: {random_bytes.hex()} vs {expected_random:08x}")
        return False

    timestamp = struct.unpack("<I", decoded_key[0:4])[0]
    tchk_got = struct.unpack("<I", decoded_key[10:14])[0]

    now_time = int(time.time())
    if timestamp > now_time:
        print(f"[*] License key timestamp is in the future: {timestamp} > {now_time}")
        return False

    if total_checksum(timestamp, expected_random) != tchk_got:
        print(f"[*] License key total checksum does not match: {total_checksum(timestamp, expected_random):08x} vs {tchk_got:08x}")
        return False

    return True


def send_response(client_socket, response_data):
    print(f"[*] Response Data: {response_data[:50]}{'...' if len(response_data) > 50 else ''} (size: {len(response_data)} bytes)")
    if isinstance(response_data, str):
        response_data = response_data.encode("utf-8")

    size = len(response_data) + 1
    response_data += b"\0"
    size_bytes = struct.pack("<I", size)
    client_socket.sendall(size_bytes + response_data)


def handle_health_check():
    global random_value
    random_value = os.urandom(8)

    print(f"[*] Generated random value for this session: {random_value.hex()}")
    seed = struct.unpack("<II", random_value)[0] ^ struct.unpack("<II", random_value)[1]
    print(f"[*] Calculated seed for libc rand: {seed:08x}")
    return b"OK" + random_value


def handle_sk_command(parts):
    if len(parts) < 5:
        return b"[ERROR] INVALID_COMMAND_FORMAT"

    software_name = parts[1]
    low_permission_flag_str = parts[3]
    license_key = parts[4]

    if low_permission_flag_str not in ("0", "1"):
        return b"[ERROR] INVALID_LOW_PERMISSION_FLAG"

    if software_name != "NanoControl":
        return b"[ERROR] UNSUPPORTED_SOFTWARE"

    if not validate_license(license_key):
        print(f"[*] Invalid license key for {software_name}")
        return b"[ERROR] INVALID_LICENSE_KEY"

    print(f"[*] License key valid for {software_name} (Low permission: {low_permission_flag_str})")
    print
    return (b"Low permission flag set. Superuser token not sent.\nKEY: " + FLAG) if low_permission_flag_str == "1" else (b"Low permission flag unset.\nSUPERUSER_TOKEN: " + SUPERUSER_TOKEN + b"\nKEY: " + FLAG)


def handle_client(client_socket, client_addr):
    try:
        print(f"[*] Client connected: {client_addr}")

        while True:
            data = client_socket.recv(1024)
            if not data:
                break

            command = data.decode("utf-8", errors="ignore").strip()
            print(f"[*] Received command: {command}")

            command_parts = command.split()
            if not command_parts:
                send_response(client_socket, b"[ERROR] EMPTY_COMMAND")
                continue

            command = command_parts[0]
            print(f"[*] Parsed command: {command}, parts: {command_parts}")
            response = None
            match command:
                case "HEALTH_CHECK":
                    response = handle_health_check()
                case "SK":
                    response = handle_sk_command(command_parts)
                case _:
                    response = b"[ERROR] INVALID_COMMAND"

            send_response(client_socket, response)
            print(f"[*] Sent response: {response[:50]}{'...' if len(response) > 50 else ''}")
            print(f"[*] Sent response of size {len(response)} bytes")

    except Exception as e:
        print(f"[!] Error handling client: {e}")
    finally:
        client_socket.close()
        print(f"[*] Client disconnected: {client_addr}")


def run_server(host, port):
    server_socket = socket()

    try:
        server_socket.bind((host, port))
        server_socket.listen(5)
        print(f"[+] Server listening on {host}:{port}")

        while True:
            client_socket, client_addr = server_socket.accept()
            handle_client(client_socket, client_addr)
    except KeyboardInterrupt:
        print("\n[+] Server shutting down...")
    except Exception as e:
        print(f"[!] Server error: {e}")
    finally:
        server_socket.close()


if __name__ == "__main__":
    run_server(os.getenv("HOST", "0.0.0.0"), int(os.getenv("PORT", 8080)))
