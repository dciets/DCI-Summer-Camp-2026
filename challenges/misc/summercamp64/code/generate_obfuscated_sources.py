#!/usr/bin/env python3
from __future__ import annotations

import ast
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parent
SRC_DIR = ROOT / "src"
OUT_DIR = SRC_DIR / "out"
HELPER_C = SRC_DIR / "helper.c"

def extract_key(helper_text: str) -> list[int]:
    match = re.search(r"KEY\[\]\s*=\s*\{([^}]*)\}", helper_text, re.S)
    if not match:
        raise SystemExit("Could not find KEY[] in src/helper.c")

    key = []
    for item in match.group(1).split(","):
        item = item.strip()
        if item:
            key.append(int(item, 0))

    if not key:
        raise SystemExit("KEY[] in src/helper.c is empty")
    return key


def xor_bytes(data: bytes, key: list[int]) -> list[int]:
    return [byte ^ key[index % len(key)] for index, byte in enumerate(data)]


def is_include_literal(source: str, start: int) -> bool:
    line_start = source.rfind("\n", 0, start) + 1
    line_end = source.find("\n", start)
    if line_end == -1:
        line_end = len(source)
    return source[line_start:line_end].lstrip().startswith("#include")


def find_string_literals(source: str) -> list[tuple[int, int, str]]:
    literals: list[tuple[int, int, str]] = []
    i = 0
    n = len(source)
    state = "normal"

    while i < n:
        ch = source[i]
        nxt = source[i + 1] if i + 1 < n else ""

        if state == "normal":
            if ch == "/" and nxt == "/":
                state = "line_comment"
                i += 2
                continue
            if ch == "/" and nxt == "*":
                state = "block_comment"
                i += 2
                continue
            if ch == "'":
                state = "char"
                i += 1
                continue
            if ch == '"':
                start = i
                i += 1
                while i < n:
                    if source[i] == "\\":
                        i += 2
                        continue
                    if source[i] == '"':
                        end = i + 1
                        if not is_include_literal(source, start):
                            literals.append((start, end, source[start:end]))
                        i = end
                        break
                    i += 1
                continue
        elif state == "line_comment":
            if ch == "\n":
                state = "normal"
        elif state == "block_comment":
            if ch == "*" and nxt == "/":
                state = "normal"
                i += 2
                continue
        elif state == "char":
            if ch == "\\":
                i += 2
                continue
            if ch == "'":
                state = "normal"

        i += 1

    return literals


def decode_literal(token: str) -> bytes:
    value = ast.literal_eval(token)
    if not isinstance(value, str):
        raise ValueError(f"Unsupported string literal: {token}")
    return value.encode("utf-8") + b"\0"


def insert_helper_include(source: str) -> str:
    if re.search(r'^\s*#include\s+"helper\.h"', source, re.M):
        return source

    include_matches = list(re.finditer(r"^\s*#include\b.*$", source, re.M))
    if not include_matches:
        return '#include "helper.h"\n' + source

    insert_at = include_matches[-1].end()
    return source[:insert_at] + '\n#include "helper.h"' + source[insert_at:]


def insert_generated_block(source: str, block: str) -> str:
    include_matches = list(re.finditer(r"^\s*#include\b.*$", source, re.M))
    if not include_matches:
        return block + "\n" + source

    insert_at = include_matches[-1].end()
    return source[:insert_at] + "\n\n" + block + source[insert_at:]


def replace_string_tokens(text: str, register_literal) -> str:
    literals = find_string_literals(text)
    for start, end, token in reversed(literals):
        text = text[:start] + register_literal(token) + text[end:]
    return text


def rewrite_top_level_defines(source: str, register_literal) -> str:
    pattern = re.compile(r'^#define\s+([A-Za-z_]\w*)\s+("(?:\\.|[^"\n])*")\s*$', re.M)

    def repl(match: re.Match[str]) -> str:
        return f"#define {match.group(1)} {register_literal(match.group(2))}"

    return pattern.sub(repl, source)


def rewrite_top_level_string_ptrs(source: str, register_literal) -> str:
    pattern = re.compile(
        r'^(static\s+)?const\s+char\s*\*\s*(?:const\s+)?([A-Za-z_]\w*)\s*=\s*("(?:\\.|[^"\n])*")\s*;\s*$',
        re.M,
    )

    def repl(match: re.Match[str]) -> str:
        return f"#define {match.group(2)} {register_literal(match.group(3))}"

    return pattern.sub(repl, source)


def rewrite_top_level_string_arrays(source: str, register_literal) -> str:
    pattern = re.compile(
        r'^(static\s+)?const\s+char\s*\*\s*(?:const\s+)?([A-Za-z_]\w*)\s*\[[^\]]*\]\s*=\s*\{(?P<body>.*?)^\};\s*$',
        re.M | re.S,
    )

    def repl(match: re.Match[str]) -> str:
        body = replace_string_tokens(match.group("body"), register_literal)
        body_lines = [line.rstrip() for line in body.strip("\n").splitlines()]
        macro_lines = [f"#define {match.group(2)} ((const char *[]) {{ \\"]
        for line in body_lines:
            macro_lines.append(f"{line} \\")
        macro_lines.append("})")
        return "\n".join(macro_lines)

    return pattern.sub(repl, source)


def build_generated_block(encoded_literals: list[list[int]]) -> str:
    lines = [
        "/* Auto-generated by generate_obfuscated_sources.py. */",
    ]
    for index, encoded in enumerate(encoded_literals):
        byte_list = ", ".join(f"0x{byte:02X}" for byte in encoded)
        lines.append(f"static const unsigned char __sc_literal_{index}[] = {{{byte_list}}};")
        lines.append(f"#define __SC_LITERAL_{index}() decode(__sc_literal_{index}, sizeof(__sc_literal_{index}))")
    lines.append("")
    return "\n".join(lines)


def transform_source(path: Path, key: list[int]) -> str:
    source = insert_helper_include(path.read_text())
    literal_map: dict[str, int] = {}
    encoded_literals: list[list[int]] = []

    def register_literal(token: str) -> str:
        index = literal_map.get(token)
        if index is None:
            encoded = xor_bytes(decode_literal(token), key)
            index = len(encoded_literals)
            literal_map[token] = index
            encoded_literals.append(encoded)
        return f"__SC_LITERAL_{index}()"

    source = rewrite_top_level_defines(source, register_literal)
    source = rewrite_top_level_string_ptrs(source, register_literal)
    source = rewrite_top_level_string_arrays(source, register_literal)
    source = replace_string_tokens(source, register_literal)

    if encoded_literals:
        generated_block = build_generated_block(encoded_literals)
        source = insert_generated_block(source, generated_block)
    return source


def main() -> None:
    key = extract_key(HELPER_C.read_text())
    OUT_DIR.mkdir(exist_ok=True)

    for stale_file in OUT_DIR.glob("*.c"):
        stale_file.unlink()

    source_files = sorted(path for path in SRC_DIR.glob("*.c") if path.parent == SRC_DIR)
    for source_file in source_files:
        transformed = transform_source(source_file, key)
        output_file = OUT_DIR / source_file.name
        output_file.write_text(transformed)


if __name__ == "__main__":
    main()
