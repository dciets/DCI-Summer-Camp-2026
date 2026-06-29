#!/usr/bin/env python3
from __future__ import annotations

import argparse
import sys
from collections import defaultdict
from pathlib import Path
from typing import Any

import yaml


def challenge_files(challenges_dir: Path) -> list[Path]:
    paths = {*challenges_dir.rglob("challenge.yml"), *challenges_dir.rglob("challenge.yaml")}
    return sorted(paths, key=lambda path: str(path))


def load_challenge(path: Path) -> dict[str, Any]:
    try:
        with path.open("r", encoding="utf-8-sig") as challenge_file:
            data = yaml.safe_load(challenge_file)
    except yaml.YAMLError as exc:
        raise ValueError(f"{path}: YAML error: {exc}") from exc

    if data is None:
        return {}
    if not isinstance(data, dict):
        raise ValueError(f"{path}: challenge YAML must contain a mapping")
    return data


def requirement_names(requirements: Any) -> list[str]:
    if requirements is None:
        return []
    if isinstance(requirements, str):
        return [requirements]
    if not isinstance(requirements, list):
        return []

    names: list[str] = []
    for requirement in requirements:
        if isinstance(requirement, str):
            names.append(requirement)
            continue
        if isinstance(requirement, dict):
            name = requirement.get("name")
            if isinstance(name, str):
                names.append(name)
    return names


def order_challenges(paths: list[Path]) -> list[Path]:
    metadata: dict[Path, dict[str, Any]] = {}
    name_to_paths: dict[str, list[Path]] = defaultdict(list)

    for path in paths:
        data = load_challenge(path)
        metadata[path] = data

        name = data.get("name")
        if isinstance(name, str) and name:
            name_to_paths[name].append(path)
        else:
            print(f"Warning: {path} has no challenge name", file=sys.stderr)

    duplicate_names = {
        name: name_paths
        for name, name_paths in name_to_paths.items()
        if len(name_paths) > 1
    }
    for name, name_paths in duplicate_names.items():
        formatted_paths = ", ".join(str(path) for path in name_paths)
        print(f'Warning: duplicate challenge name "{name}" in {formatted_paths}', file=sys.stderr)

    unique_name_to_path = {
        name: name_paths[0]
        for name, name_paths in name_to_paths.items()
        if len(name_paths) == 1
    }

    path_positions = {path: position for position, path in enumerate(paths)}
    dependencies: dict[Path, set[Path]] = {path: set() for path in paths}
    dependents: dict[Path, set[Path]] = {path: set() for path in paths}

    for path in paths:
        for requirement_name in requirement_names(metadata[path].get("requirements")):
            requirement_path = unique_name_to_path.get(requirement_name)
            if requirement_path is None:
                print(
                    f'Warning: {path} requires unknown or duplicate challenge "{requirement_name}"',
                    file=sys.stderr,
                )
                continue
            if requirement_path == path:
                print(f"Warning: {path} requires itself", file=sys.stderr)
                continue

            dependencies[path].add(requirement_path)
            dependents[requirement_path].add(path)

    ready = sorted(
        (path for path in paths if not dependencies[path]),
        key=lambda path: path_positions[path],
    )
    ordered: list[Path] = []

    while ready:
        path = ready.pop(0)
        ordered.append(path)

        for dependent in sorted(dependents[path], key=lambda item: path_positions[item]):
            dependencies[dependent].discard(path)
            if not dependencies[dependent]:
                ready.append(dependent)
        ready.sort(key=lambda item: path_positions[item])

    if len(ordered) != len(paths):
        cycle_paths = [path for path in paths if dependencies[path]]
        formatted_paths = ", ".join(str(path) for path in cycle_paths)
        raise ValueError(f"challenge requirement cycle detected: {formatted_paths}")

    return ordered


def main() -> int:
    parser = argparse.ArgumentParser(
        description="List challenge.yml files in an order suitable for ctfcli imports."
    )
    parser.add_argument("challenges_dir", type=Path)
    args = parser.parse_args()

    try:
        paths = order_challenges(challenge_files(args.challenges_dir))
    except ValueError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1

    for path in paths:
        print(path)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
