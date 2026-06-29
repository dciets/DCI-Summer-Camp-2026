#!/usr/bin/env python3

import argparse
import pathlib
import subprocess
import sys


def parse_args():
    parser = argparse.ArgumentParser(
        description="Run obfuscate.py on an input file and rewrite runner.c with the resulting payload."
    )
    parser.add_argument("input_file", help="File to obfuscate and embed.")
    parser.add_argument(
        "--runner",
        default="runner.c",
        help="Path to runner.c to rewrite.",
    )
    parser.add_argument(
        "--obfuscate-script",
        default="obfuscate.py",
        help="Path to obfuscate.py.",
    )
    parser.add_argument(
        "--generator-script",
        default="generate_runner.py",
        help="Path to generate_runner.py.",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    input_path = pathlib.Path(args.input_file)
    obfuscate_script = pathlib.Path(args.obfuscate_script)
    generator_script = pathlib.Path(args.generator_script)

    subprocess.run(
        ["python", str(obfuscate_script), str(input_path)],
        check=True,
        text=True,
    )
    hex_payload = "obfuscated_payload.hex"
    if not hex_payload:
        raise ValueError("obfuscate.py did not produce a hex payload")

    subprocess.run(
        [
            sys.executable,
            str(generator_script),
            "--hex-file",
            hex_payload,
            "--runner",
            args.runner,
        ],
        check=True,
    )


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"error: {exc}", file=sys.stderr)
        sys.exit(1)
