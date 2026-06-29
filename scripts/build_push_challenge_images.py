#!/usr/bin/env python3

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any


EXCLUDE_FILE_NAME = ".exclude"
COMPOSE_FILE_NAMES = (
    "compose.yaml",
    "compose.yml",
    "docker-compose.yaml",
    "docker-compose.yml",
)


@dataclass(frozen=True)
class ComposeServiceBuild:
    service_name: str
    compose_file: Path
    dockerfile: Path
    context: Path


@dataclass(frozen=True)
class ImageBuild:
    index: int
    category: str
    challenge_name: str
    image_name: str
    legacy_image_name: str
    tag: str
    dockerfile: Path
    context: Path
    compose_services: tuple[ComposeServiceBuild, ...]


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Find Dockerfiles under challenges/[CATEGORY]/[CHALLENGE_NAME], "
            "let you exclude entries, then build and push the selected images."
        )
    )
    parser.add_argument(
        "registry",
        help="Docker registry (Forgjo or Gitlab)",
        choices=["forgejo", "gitlab"],
    )
    parser.add_argument("--owner", help="Registry owner or namespace", default="summercamp")
    parser.add_argument(
        "--challenges-dir",
        default="../challenges",
        type=Path,
        help="Challenge root to scan, relative to this script by default",
    )
    parser.add_argument(
        "--tag",
        default="latest",
        help="Docker image tag to use for every image (default: latest)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Print the docker commands without running them",
    )
    return parser.parse_args()


def slugify_image_name(*parts: str) -> str:
    raw = "-".join(part for part in parts if part)
    slug = re.sub(r"[^a-z0-9]+", "-", raw.lower()).strip("-")
    if not slug:
        raise ValueError(f"cannot derive a Docker image name from {parts!r}")
    return slug


def slugify_legacy_image_name(name: str) -> str:
    slug = re.sub(r"[^a-z0-9._-]+", "-", name.lower()).strip("._-")
    if not slug:
        raise ValueError(f"cannot derive a Docker image name from {name!r}")
    return slug


def resolve_challenges_dir(script_dir: Path, challenges_dir: Path) -> Path:
    if challenges_dir.is_absolute():
        return challenges_dir
    return script_dir / challenges_dir


def strip_inline_comment(value: str) -> str:
    quote: str | None = None
    escaped = False
    for index, char in enumerate(value):
        if escaped:
            escaped = False
            continue
        if char == "\\":
            escaped = True
            continue
        if quote:
            if char == quote:
                quote = None
            continue
        if char in {"'", '"'}:
            quote = char
            continue
        if char == "#" and (index == 0 or value[index - 1].isspace()):
            return value[:index].rstrip()
    return value.strip()


def unquote_yaml_scalar(value: str) -> str:
    value = strip_inline_comment(value).strip()
    if len(value) >= 2 and value[0] == value[-1] and value[0] in {"'", '"'}:
        return value[1:-1]
    return value


def is_local_compose_path(value: Any) -> bool:
    if not isinstance(value, str):
        return False
    return "://" not in value and "${" not in value and "$" not in value


def resolve_compose_path(value: str, compose_dir: Path) -> Path:
    path = Path(value).expanduser()
    if not path.is_absolute():
        path = compose_dir / path
    return path.resolve()


def compose_build_from_value(
    service_name: str, compose_file: Path, build: Any
) -> ComposeServiceBuild | None:
    if isinstance(build, str):
        context_raw = build
        dockerfile_raw = "Dockerfile"
    elif isinstance(build, dict):
        context_raw = build.get("context", ".")
        dockerfile_raw = build.get("dockerfile", "Dockerfile")
    else:
        return None

    if not is_local_compose_path(context_raw) or not is_local_compose_path(dockerfile_raw):
        return None

    context = resolve_compose_path(context_raw, compose_file.parent)
    dockerfile = Path(dockerfile_raw)
    if dockerfile.is_absolute():
        dockerfile_path = dockerfile.resolve()
    else:
        dockerfile_path = (context / dockerfile).resolve()

    return ComposeServiceBuild(
        service_name=service_name,
        compose_file=compose_file,
        dockerfile=dockerfile_path,
        context=context,
    )


def parse_compose_builds_with_yaml(
    compose_file: Path,
) -> list[ComposeServiceBuild] | None:
    try:
        import yaml  # type: ignore[import-not-found]
    except ModuleNotFoundError:
        return None

    data = yaml.safe_load(compose_file.read_text(encoding="utf-8")) or {}
    if not isinstance(data, dict):
        return []

    services = data.get("services", {})
    if not isinstance(services, dict):
        return []

    builds: list[ComposeServiceBuild] = []
    for service_name, service in services.items():
        if not isinstance(service_name, str) or not isinstance(service, dict):
            continue
        service_build = compose_build_from_value(
            service_name, compose_file, service.get("build")
        )
        if service_build:
            builds.append(service_build)

    return builds


def parse_yaml_key(line: str) -> tuple[int, str, str] | None:
    stripped = line.lstrip(" ")
    if not stripped or stripped.startswith("#"):
        return None

    indent = len(line) - len(stripped)
    match = re.match(r"([A-Za-z0-9_.-]+):(?:\s*(.*))?$", stripped)
    if not match:
        return None

    return indent, match.group(1), match.group(2) or ""


def parse_compose_builds_without_yaml(compose_file: Path) -> list[ComposeServiceBuild]:
    services_indent: int | None = None
    current_service: str | None = None
    service_indent: int | None = None
    build_indent: int | None = None
    build_context: str | None = None
    build_dockerfile: str | None = None
    builds: list[ComposeServiceBuild] = []

    def flush_build() -> None:
        nonlocal build_indent, build_context, build_dockerfile
        if current_service is None or build_context is None:
            build_indent = None
            build_context = None
            build_dockerfile = None
            return

        build = {
            "context": build_context,
            "dockerfile": build_dockerfile or "Dockerfile",
        }
        service_build = compose_build_from_value(current_service, compose_file, build)
        if service_build:
            builds.append(service_build)

        build_indent = None
        build_context = None
        build_dockerfile = None

    for line in compose_file.read_text(encoding="utf-8").splitlines():
        parsed = parse_yaml_key(line)
        if not parsed:
            continue

        indent, key, raw_value = parsed
        value = unquote_yaml_scalar(raw_value)

        if services_indent is None:
            if key == "services":
                services_indent = indent
            continue

        if indent <= services_indent:
            flush_build()
            current_service = None
            service_indent = None
            if key != "services":
                services_indent = None
            continue

        if service_indent is None or indent == services_indent + 2:
            flush_build()
            current_service = key
            service_indent = indent
            continue

        if current_service is None or service_indent is None:
            continue

        if indent <= service_indent:
            flush_build()
            current_service = key
            service_indent = indent
            continue

        if indent == service_indent + 2 and key == "build":
            flush_build()
            if value:
                service_build = compose_build_from_value(current_service, compose_file, value)
                if service_build:
                    builds.append(service_build)
            else:
                build_indent = indent
                build_context = "."
                build_dockerfile = "Dockerfile"
            continue

        if build_indent is not None and indent > build_indent:
            if key == "context":
                build_context = value
            elif key == "dockerfile":
                build_dockerfile = value
            continue

    flush_build()
    return builds


def parse_compose_builds(compose_file: Path) -> list[ComposeServiceBuild]:
    try:
        yaml_builds = parse_compose_builds_with_yaml(compose_file)
    except Exception as exc:  # pragma: no cover - defensive fallback for unusual YAML
        print(
            f"Warning: could not parse {compose_file} with PyYAML ({exc}); "
            "using a limited parser.",
            file=sys.stderr,
        )
        yaml_builds = None

    if yaml_builds is not None:
        return yaml_builds

    return parse_compose_builds_without_yaml(compose_file)


def discover_compose_service_builds(
    challenge_root: Path,
) -> dict[Path, list[ComposeServiceBuild]]:
    matches: dict[Path, list[ComposeServiceBuild]] = {}
    for compose_file_name in COMPOSE_FILE_NAMES:
        compose_file = challenge_root / compose_file_name
        if not compose_file.is_file():
            continue
        for service_build in parse_compose_builds(compose_file):
            matches.setdefault(service_build.dockerfile, []).append(service_build)
    return matches


def image_name_parts_for_dockerfile(relative_dockerfile: Path) -> list[str]:
    parts = list(relative_dockerfile.parent.parts)
    if relative_dockerfile.name != "Dockerfile":
        parts.append(relative_dockerfile.stem)
    return parts


def image_name_parts_for_compose(
    category: str, challenge_name: str, compose_services: tuple[ComposeServiceBuild, ...]
) -> list[str]:
    service_names = sorted({service.service_name for service in compose_services})
    return [category, challenge_name, *service_names]


def unique_image_name(base_name: str, counts: dict[str, int]) -> str:
    counts[base_name] = counts.get(base_name, 0) + 1
    if counts[base_name] == 1:
        return base_name
    return f"{base_name}-{counts[base_name]}"


def discover_builds(
    script_dir: Path, challenges_dir: Path, registry: str, owner: str, tag: str
) -> list[ImageBuild]:
    dockerfiles = sorted(challenges_dir.rglob("Dockerfile"))
    compose_build_cache: dict[Path, dict[Path, list[ComposeServiceBuild]]] = {}
    image_name_counts: dict[str, int] = {}
    legacy_per_challenge_count: dict[tuple[str, str], int] = {}
    builds: list[ImageBuild] = []

    for dockerfile in dockerfiles:
        relative = dockerfile.relative_to(challenges_dir)
        if len(relative.parts) < 3:
            print(
                f"Skipping {dockerfile.relative_to(script_dir)}: expected "
                "challenges/[CATEGORY]/[CHALLENGE_NAME]/...",
                file=sys.stderr,
            )
            continue

        category = relative.parts[0]
        challenge_name = relative.parts[1]
        challenge_key = (category, challenge_name)
        legacy_per_challenge_count[challenge_key] = (
            legacy_per_challenge_count.get(challenge_key, 0) + 1
        )
        legacy_image_name = (
            f"{slugify_legacy_image_name(challenge_name)}-"
            f"{legacy_per_challenge_count[challenge_key]}"
        )
        challenge_root = challenges_dir / category / challenge_name
        if challenge_root not in compose_build_cache:
            compose_build_cache[challenge_root] = discover_compose_service_builds(challenge_root)

        compose_services = tuple(
            sorted(
                compose_build_cache[challenge_root].get(dockerfile.resolve(), []),
                key=lambda service: (str(service.compose_file), service.service_name),
            )
        )
        if compose_services:
            image_parts = image_name_parts_for_compose(category, challenge_name, compose_services)
            context = compose_services[0].context
        else:
            image_parts = image_name_parts_for_dockerfile(relative)
            context = dockerfile.parent

        image_name = unique_image_name(slugify_image_name(*image_parts), image_name_counts)
        image_tag = f"{registry.rstrip('/')}/{owner.strip('/')}/{image_name}:{tag}"
        builds.append(
            ImageBuild(
                index=len(builds) + 1,
                category=category,
                challenge_name=challenge_name,
                image_name=image_name,
                legacy_image_name=legacy_image_name,
                tag=image_tag,
                dockerfile=dockerfile,
                context=context,
                compose_services=compose_services,
            )
        )

    return builds


def format_path(path: Path, root: Path) -> str:
    try:
        return str(path.relative_to(root))
    except ValueError:
        return os.path.relpath(path, root)


def print_builds(
    builds: list[ImageBuild], root: Path, heading: str = "Discovered image builds"
) -> None:
    if not builds:
        print("No Dockerfiles found.")
        return

    index_width = len(str(len(builds)))
    image_width = max(len(build.image_name) for build in builds)
    print(f"{heading}:")
    for index, build in enumerate(builds, start=1):
        print(
            f"  {index:>{index_width}}. "
            f"{build.image_name:<{image_width}}  "
            f"{format_path(build.dockerfile, root)}"
        )
        if build.compose_services:
            service_refs = ", ".join(
                f"{service.service_name} ({format_path(service.compose_file, root)})"
                for service in build.compose_services
            )
            print(f"      compose: {service_refs}")
        print(f"      tag:     {build.tag}")
        print(f"      context: {format_path(build.context, root)}")


def read_excluded_images(exclude_file: Path) -> set[str]:
    if not exclude_file.exists():
        return set()

    excluded: set[str] = set()
    for line in exclude_file.read_text(encoding="utf-8").splitlines():
        image_name = line.strip()
        if image_name and not image_name.startswith("#"):
            excluded.add(image_name)
    return excluded


def append_excluded_images(exclude_file: Path, image_names: list[str]) -> list[str]:
    existing = read_excluded_images(exclude_file)
    new_names = [image_name for image_name in image_names if image_name not in existing]
    if not new_names:
        return []

    prefix = ""
    if exclude_file.exists():
        current = exclude_file.read_text(encoding="utf-8")
        if current and not current.endswith("\n"):
            prefix = "\n"

    with exclude_file.open("a", encoding="utf-8") as file:
        file.write(prefix)
        for image_name in new_names:
            file.write(f"{image_name}\n")

    return new_names


def apply_saved_exclusions(
    builds: list[ImageBuild], excluded_images: set[str]
) -> tuple[list[ImageBuild], list[ImageBuild]]:
    selected: list[ImageBuild] = []
    excluded: list[ImageBuild] = []

    for build in builds:
        if (
            build.image_name in excluded_images
            or build.legacy_image_name in excluded_images
        ):
            excluded.append(build)
        else:
            selected.append(build)

    return selected, excluded


def parse_exclusions(raw: str, max_index: int) -> set[int]:
    excluded: set[int] = set()
    raw = raw.strip()
    if not raw:
        return excluded

    for part in raw.split(","):
        token = part.strip()
        if not token:
            continue

        if "-" in token:
            start_raw, end_raw = token.split("-", 1)
            start = int(start_raw.strip())
            end = int(end_raw.strip())
            if start > end:
                start, end = end, start
            excluded.update(range(start, end + 1))
        else:
            excluded.add(int(token))

    invalid = sorted(index for index in excluded if index < 1 or index > max_index)
    if invalid:
        raise ValueError(f"invalid index(es): {', '.join(str(index) for index in invalid)}")

    return excluded


def prompt_exclusions(builds: list[ImageBuild]) -> tuple[list[ImageBuild], list[ImageBuild]]:
    if not builds:
        return [], []

    while True:
        raw = input(
            "\nEnter Dockerfile numbers to exclude, comma-separated "
            "(ranges allowed, blank keeps all): "
        )
        try:
            excluded = parse_exclusions(raw, len(builds))
        except ValueError as exc:
            print(f"Invalid exclusion list: {exc}")
            continue

        selected: list[ImageBuild] = []
        excluded_builds: list[ImageBuild] = []
        for index, build in enumerate(builds, start=1):
            if index in excluded:
                excluded_builds.append(build)
            else:
                selected.append(build)

        return selected, excluded_builds


def confirm(prompt: str) -> bool:
    answer = input(f"{prompt} [y/N]: ").strip().lower()
    return answer in {"y", "yes"}


def get_registry_url(registry: str) -> str:
    if registry == "forgejo":
        return "git.etsmtl.club"
    elif registry == "gitlab":
        return "registry.gitlab.com/dci-summer-camp"
    else:
        raise ValueError(f"unsupported registry: {registry}")

def run_command(command: list[str], dry_run: bool) -> None:
    print("+ " + " ".join(command))
    if dry_run:
        return
    subprocess.run(command, check=True)


def build_and_push(builds: list[ImageBuild], dry_run: bool) -> None:
    for build in builds:
        command = ["docker", "build", "-t", build.tag]
        if build.dockerfile.resolve() != (build.context / "Dockerfile").resolve():
            command.extend(["-f", str(build.dockerfile)])
        command.append(str(build.context))
        run_command(command, dry_run)
        run_command(["docker", "push", build.tag], dry_run)


def login(registry: str) -> None:
    if registry == "forgejo":
        run_command(["./forgejo.auth.sh"], dry_run=False)
    elif registry == "gitlab":
        run_command(["./gitlab.auth.sh"], dry_run=False)
    else:
        raise ValueError(f"unsupported registry: {registry}")


def main() -> int:
    args = parse_args()
    script_dir = Path(__file__).resolve().parent
    challenges_dir = resolve_challenges_dir(script_dir, args.challenges_dir).resolve()

    if not challenges_dir.is_dir():
        print(f"Challenge directory does not exist: {challenges_dir}", file=sys.stderr)
        return 1

    registry = get_registry_url(args.registry)

    builds = discover_builds(
        script_dir=script_dir,
        challenges_dir=challenges_dir,
        registry=registry,
        owner=args.owner,
        tag=args.tag,
    )
    exclude_file = script_dir / EXCLUDE_FILE_NAME
    excluded_images = read_excluded_images(exclude_file)
    builds, saved_excluded = apply_saved_exclusions(builds, excluded_images)
    if saved_excluded:
        print(
            f"Skipping {len(saved_excluded)} image(s) from {exclude_file.name}: "
            + ", ".join(build.image_name for build in saved_excluded)
        )

    print_builds(builds, script_dir)

    selected, newly_excluded = prompt_exclusions(builds)
    saved_names = append_excluded_images(
        exclude_file, [build.image_name for build in newly_excluded]
    )
    if saved_names:
        print(
            f"Saved {len(saved_names)} exclusion(s) to {exclude_file.name}: "
            + ", ".join(saved_names)
        )

    if not selected:
        print("No Dockerfiles selected.")
        return 0

    print()
    print_builds(selected, script_dir, heading="Selected image builds")

    action = "print commands for" if args.dry_run else "build and push"
    if not confirm(f"\nProceed to {action} {len(selected)} image(s)?"):
        print("Aborted.")
        return 0

    try:
        if not args.dry_run:
            login(args.registry)
        build_and_push(selected, args.dry_run)
    except subprocess.CalledProcessError as exc:
        print(f"Command failed with exit code {exc.returncode}.", file=sys.stderr)
        return exc.returncode

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
