#!/usr/bin/env python3

import argparse
import pathlib
import re
import sys


OP_AND = 1
OP_OR = 2
OP_NOT = 3
OP_JMP = 4
OP_HALT = 5
OP_XOR_MASK_RANGE = 6
OP_REVERSE_XOR_BLOCKS = 7
KEYS = (0xC3, 0x1F, 0xE8, 0x35, 0x8A)
AES_KEY = bytes.fromhex("1d2937586f0e83d4bfc11276e3844e2210350d78a29add9061fae8a1c24a54f0")
AES_IV = bytes.fromhex("5ca3f96e69f407b5aeb8729f1ee321df")


def parse_args():
    parser = argparse.ArgumentParser(
        description="Rewrite runner.c with a new encrypted hex payload and static kProgram."
    )
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--hex", dest="hex_string", help="Hex payload to embed.")
    group.add_argument(
        "--hex-file",
        dest="hex_file",
        help="Path to a file containing the hex payload.",
    )
    parser.add_argument(
        "--runner",
        default="obfuscate/runner.c",
        help="Path to runner.c to rewrite.",
    )
    return parser.parse_args()


def load_hex_payload(args):
    if args.hex_string is not None:
        hex_string = args.hex_string.strip()
    else:
        hex_string = pathlib.Path(args.hex_file).read_text().strip()

    hex_string = "".join(hex_string.split())
    if not re.fullmatch(r"[0-9a-fA-F]*", hex_string):
        raise ValueError("payload is not valid hex")
    if len(hex_string) % 2 != 0:
        raise ValueError("payload hex length must be even")
    return hex_string.lower()


def parse_mask(src):
    match = re.search(r"static const uint8_t kMask\[] = \{(.*?)\n\};", src, re.S)
    if match is None:
        raise ValueError("could not find kMask in runner.c")
    return [int(token, 16) for token in re.findall(r"0x[0-9A-Fa-f]+", match.group(1))]


def emit_u8(buf, value):
    buf.append(value & 0xFF)


def emit_u32(buf, value):
    buf.append(value & 0xFF)
    buf.append((value >> 8) & 0xFF)
    buf.append((value >> 16) & 0xFF)
    buf.append((value >> 24) & 0xFF)


def emit_and(buf, dst, lhs, rhs):
    emit_u8(buf, OP_AND)
    emit_u32(buf, dst)
    emit_u32(buf, lhs)
    emit_u32(buf, rhs)


def emit_or(buf, dst, lhs, rhs):
    emit_u8(buf, OP_OR)
    emit_u32(buf, dst)
    emit_u32(buf, lhs)
    emit_u32(buf, rhs)


def emit_not(buf, dst, src):
    emit_u8(buf, OP_NOT)
    emit_u32(buf, dst)
    emit_u32(buf, src)


def emit_jmp(buf, target):
    emit_u8(buf, OP_JMP)
    emit_u32(buf, target)


def emit_halt(buf):
    emit_u8(buf, OP_HALT)


def emit_xor_mask_range(buf, data_base, mask_base, data_len, mask_len):
    emit_u8(buf, OP_XOR_MASK_RANGE)
    emit_u32(buf, data_base)
    emit_u32(buf, mask_base)
    emit_u32(buf, data_len)
    emit_u32(buf, mask_len)


def emit_reverse_xor_blocks(buf, data_base, block_base, data_len, block_size, key_addr):
    emit_u8(buf, OP_REVERSE_XOR_BLOCKS)
    emit_u32(buf, data_base)
    emit_u32(buf, block_base)
    emit_u32(buf, data_len)
    emit_u32(buf, block_size)
    emit_u32(buf, key_addr)


def emit_copy(buf, dst, src, zero_addr):
    emit_or(buf, dst, src, zero_addr)


def emit_xor(buf, dst, lhs, rhs, tmp1_addr, tmp2_addr):
    emit_or(buf, tmp1_addr, lhs, rhs)
    emit_and(buf, tmp2_addr, lhs, rhs)
    emit_not(buf, tmp2_addr, tmp2_addr)
    emit_and(buf, dst, tmp1_addr, tmp2_addr)


def build_program(data_len, mask_len):
    data_base = 0
    mask_base = data_base + data_len
    block_base = mask_base + mask_len
    key_addrs = [block_base + 256 + 3 + i for i in range(len(KEYS))]
    buf = []

    emit_xor_mask_range(buf, data_base, mask_base, data_len, mask_len)

    for block_size, key_addr in zip((256, 128, 64, 32, 16), key_addrs):
        emit_reverse_xor_blocks(buf, data_base, block_base, data_len, block_size, key_addr)

    emit_halt(buf)
    return buf


def aes_gf_mul(lhs, rhs):
    result = 0
    value = lhs
    factor = rhs
    for _ in range(8):
        if factor & 1:
            result ^= value
        factor >>= 1
        value = ((value << 1) & 0xFF) ^ (0x1B if value & 0x80 else 0)
    return result


def aes_gf_pow(value, power):
    result = 1
    base = value
    exponent = power
    while exponent:
        if exponent & 1:
            result = aes_gf_mul(result, base)
        exponent >>= 1
        base = aes_gf_mul(base, base)
    return result


def aes_rotl8(value, shift):
    return ((value << shift) | (value >> (8 - shift))) & 0xFF


def aes_sbox_byte(value):
    if value == 0:
        inv = 0
    else:
        inv = aes_gf_pow(value, 254)
    return inv ^ aes_rotl8(inv, 1) ^ aes_rotl8(inv, 2) ^ aes_rotl8(inv, 3) ^ aes_rotl8(inv, 4) ^ 0x63


def aes_build_sbox():
    return [aes_sbox_byte(i) for i in range(256)]


def aes_sub_word(sbox, word):
    return [sbox[b] for b in word]


def aes_rot_word(word):
    return word[1:] + word[:1]


def aes_expand_key(key_bytes):
    sbox = aes_build_sbox()
    nk = 8
    nr = 14
    words = [list(key_bytes[i : i + 4]) for i in range(0, len(key_bytes), 4)]
    rcon = 1

    while len(words) < 4 * (nr + 1):
        temp = words[-1][:]
        word_index = len(words)
        if word_index % nk == 0:
            temp = aes_sub_word(sbox, aes_rot_word(temp))
            temp[0] ^= rcon
            rcon = aes_gf_mul(rcon, 2)
        elif word_index % nk == 4:
            temp = aes_sub_word(sbox, temp)
        prev = words[-nk]
        words.append([a ^ b for a, b in zip(prev, temp)])

    return sbox, [byte for word in words for byte in word]


def aes_add_round_key(state, round_keys, round_index):
    base = round_index * 16
    for i in range(16):
        state[i] ^= round_keys[base + i]


def aes_sub_bytes(state, sbox):
    for i in range(16):
        state[i] = sbox[state[i]]


def aes_shift_rows(state):
    state[1], state[5], state[9], state[13] = state[5], state[9], state[13], state[1]
    state[2], state[6], state[10], state[14] = state[10], state[14], state[2], state[6]
    state[3], state[7], state[11], state[15] = state[15], state[3], state[7], state[11]


def aes_mix_single_column(column):
    a0, a1, a2, a3 = column
    return [
        aes_gf_mul(a0, 2) ^ aes_gf_mul(a1, 3) ^ a2 ^ a3,
        a0 ^ aes_gf_mul(a1, 2) ^ aes_gf_mul(a2, 3) ^ a3,
        a0 ^ a1 ^ aes_gf_mul(a2, 2) ^ aes_gf_mul(a3, 3),
        aes_gf_mul(a0, 3) ^ a1 ^ a2 ^ aes_gf_mul(a3, 2),
    ]


def aes_mix_columns(state):
    for col in range(0, 16, 4):
        state[col : col + 4] = aes_mix_single_column(state[col : col + 4])


def aes_encrypt_block(block, sbox, round_keys):
    state = list(block)
    aes_add_round_key(state, round_keys, 0)
    for round_index in range(1, 14):
        aes_sub_bytes(state, sbox)
        aes_shift_rows(state)
        aes_mix_columns(state)
        aes_add_round_key(state, round_keys, round_index)
    aes_sub_bytes(state, sbox)
    aes_shift_rows(state)
    aes_add_round_key(state, round_keys, 14)
    return bytes(state)


def pkcs7_pad(data):
    pad = 16 - (len(data) % 16)
    return data + bytes([pad]) * pad


def encrypt_cbc(plain):
    sbox, round_keys = aes_expand_key(AES_KEY)
    padded = pkcs7_pad(plain)
    prev = AES_IV
    out = bytearray()

    for offset in range(0, len(padded), 16):
        block = bytes(a ^ b for a, b in zip(padded[offset : offset + 16], prev))
        prev = aes_encrypt_block(block, sbox, round_keys)
        out.extend(prev)

    return bytes(out)


def format_program(program):
    lines = []
    for i in range(0, len(program), 12):
        chunk = ", ".join(f"0x{byte:02X}" for byte in program[i : i + 12])
        lines.append(f"    {chunk},")
    return "\n".join(lines)


def format_u8_array(data):
    lines = []
    for i in range(0, len(data), 12):
        chunk = ", ".join(f"0x{byte:02X}" for byte in data[i : i + 12])
        lines.append(f"    {chunk},")
    return "\n".join(lines)


def replace_khexdata_plain_len(src, hex_string):
    pattern = r"static const size_t kHexDataPlainLen = \d+;"
    replacement = f"static const size_t kHexDataPlainLen = {len(hex_string)};"
    new_src, count = re.subn(pattern, replacement, src, count=1)
    if count != 1:
        raise ValueError("could not replace kHexDataPlainLen")
    return new_src


def replace_khexdata_cipher(src, formatted_cipher):
    pattern = r"(static const uint8_t kHexDataCipher\[] = \{\n)(.*?)(\n\};)"
    new_src, count = re.subn(pattern, rf"\1{formatted_cipher}\3", src, count=1, flags=re.S)
    if count != 1:
        raise ValueError("could not replace kHexDataCipher")
    return new_src


def replace_kprogram(src, formatted_program):
    pattern = r"(static uint8_t kProgram\[] = \{\n)(.*?)(\n\};)"
    new_src, count = re.subn(pattern, rf"\1{formatted_program}\3", src, count=1, flags=re.S)
    if count != 1:
        raise ValueError("could not replace kProgram")
    return new_src


def main():
    args = parse_args()
    runner_path = pathlib.Path(args.runner)
    src = runner_path.read_text()
    hex_string = load_hex_payload(args)
    mask = parse_mask(src)
    program = build_program(len(hex_string) // 2, len(mask))
    cipher = encrypt_cbc(hex_string.encode("ascii"))
    src = replace_khexdata_plain_len(src, hex_string)
    src = replace_khexdata_cipher(src, format_u8_array(cipher))
    src = replace_kprogram(src, format_program(program))
    new_runner_path = runner_path.parent / "new_runner.c"
    new_runner_path.write_text(src)
    print(f"updated {new_runner_path} with {len(hex_string) // 2} payload bytes and {len(program)} program bytes")


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"error: {exc}", file=sys.stderr)
        sys.exit(1)
