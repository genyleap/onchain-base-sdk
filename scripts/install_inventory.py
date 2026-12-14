#!/usr/bin/env python3
"""Record and verify the files and declared CMake links of one SDK installation.

Development evidence only: no dependency authenticity, binary provenance,
license conclusion or complete SBOM is inferred from installed bytes.
Run against a quiescent, dedicated prefix and its trusted install manifest.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import sys

SCHEMA = "onchain-base-sdk.install-inventory.v1"
TARGET = re.compile(r"^add_library\(OnchainBaseSdk::([A-Za-z0-9_]+) STATIC IMPORTED\)$")
LINKS = re.compile(r'^  INTERFACE_LINK_LIBRARIES "([^"]*)"$')
LINK = re.compile(r"[A-Za-z0-9_+.:-]+")
EXPORT = re.compile(r"OnchainBaseSdk[A-Za-z]*Targets\.cmake")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def fail_walk(error):
    raise error


def relative_path(path, prefix):
    require(path.is_absolute() and ".." not in path.parts,
            "Manifest path must be absolute and normalized")
    require(path.is_relative_to(prefix) and path != prefix,
            "Manifest entry outside installation prefix")
    relative = path.relative_to(prefix).as_posix()
    require(not any(ord(char) < 32 or ord(char) == 127 for char in relative),
            "Unsupported control character in installation path")
    return relative


def expected_files(manifest, prefix):
    entries = set()
    for line in manifest.read_text(encoding="utf-8").splitlines():
        require(bool(line), "Empty manifest entry")
        relative = relative_path(Path(line), prefix)
        require(relative not in entries, f"Duplicate manifest entry: {relative}")
        entries.add(relative)
    require(bool(entries), "Empty installation manifest")
    return entries


def actual_files(prefix):
    entries = set()
    for directory, dirs, files in os.walk(prefix, followlinks=False, onerror=fail_walk):
        for name in dirs:
            path = Path(directory) / name
            require(stat.S_ISDIR(path.lstat().st_mode),
                    f"Unsupported directory entry: {relative_path(path, prefix)}")
        for name in files:
            path = Path(directory) / name
            relative = relative_path(path, prefix)
            require(stat.S_ISREG(path.lstat().st_mode), f"Nonregular file: {relative}")
            entries.add(relative)
    return entries


def digest_file(path, relative):
    before = path.lstat()
    require(stat.S_ISREG(before.st_mode), f"Nonregular file: {relative}")
    digest = hashlib.sha256()
    size = 0
    with path.open("rb") as stream:
        opened = os.fstat(stream.fileno())
        require(os.path.samestat(before, opened), f"File replaced: {relative}")
        while chunk := stream.read(1024 * 1024):
            digest.update(chunk)
            size += len(chunk)
        after = os.fstat(stream.fileno())
    current = path.lstat()
    require(os.path.samestat(before, current) and
            before.st_size == after.st_size == current.st_size == size and
            before.st_mtime_ns == after.st_mtime_ns == current.st_mtime_ns,
            f"File changed while hashing: {relative}")
    return {"path": relative, "bytes": size, "sha256": digest.hexdigest()}


def parse_link(item):
    # Current generated CMake export grammar only. Do not evaluate CMake code.
    wrapper = r"\$<LINK_ONLY:"
    if item.startswith(wrapper) and item.endswith(">"):
        item = item[len(wrapper):-1]
    require(bool(LINK.fullmatch(item)), "Unsupported exported link expression")
    return item


def exported_targets(prefix, files):
    targets = {}
    for relative in sorted(files):
        if not EXPORT.fullmatch(Path(relative).name):
            continue
        current = None
        seen_links = set()
        for line in (prefix / relative).read_text(encoding="utf-8").splitlines():
            target = TARGET.fullmatch(line)
            if target:
                current = "OnchainBaseSdk::" + target[1]
                require(current not in targets, f"Duplicate exported target: {current}")
                targets[current] = set()
            elif line.startswith(("add_library(OnchainBaseSdk::", "add_executable(OnchainBaseSdk::")):
                raise ValueError("Unsupported SDK export target declaration")
            elif line.startswith("  INTERFACE_LINK_LIBRARIES"):
                match = LINKS.fullmatch(line)
                require(current is not None and current not in seen_links and match is not None,
                        "Unsupported exported link declaration")
                seen_links.add(current)
                if match[1]:
                    targets[current].update(parse_link(item) for item in match[1].split(";"))
    require("OnchainBaseSdk::Core" in targets, "SDK Core export missing")
    external = set()
    for name, links in targets.items():
        for link in links:
            if link.startswith("OnchainBaseSdk::"):
                require(link in targets, f"Missing exported dependency of {name}: {link}")
            else:
                external.add(link)
    return [{"target": name, "declaredLinks": sorted(links)}
            for name, links in sorted(targets.items())], sorted(external)


def collect(prefix, manifest):
    require(prefix.is_dir() and not prefix.is_symlink(), "Invalid installation prefix")
    prefix = prefix.resolve(strict=True)
    require(prefix != Path(prefix.anchor), "Installation prefix must not be filesystem root")
    expected = expected_files(manifest, prefix)
    actual = actual_files(prefix)
    missing = sorted(expected - actual)
    extra = sorted(actual - expected)
    require(not missing and not extra,
            f"Installation file set differs: missing={missing!r}; unexpected={extra!r}")
    files = [digest_file(prefix / relative, relative) for relative in sorted(expected)]
    targets, external = exported_targets(prefix, expected)
    require(actual_files(prefix) == expected, "Installation file set changed during inventory")
    return {"schema": SCHEMA, "package": "onchain-base-sdk",
            "scope": "installed files and declared CMake links only",
            "fileCount": len(files), "totalBytes": sum(file["bytes"] for file in files),
            "files": files, "exportedTargets": targets, "externalLinkRequirements": external,
            "provenanceVerified": False, "completeSbom": False}


def encode(inventory):
    return (json.dumps(inventory, ensure_ascii=True, indent=2, sort_keys=True) + "\n").encode()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", type=Path)
    parser.add_argument("manifest", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--output", type=Path, help="Create a new inventory outside the prefix")
    mode.add_argument("--check", type=Path, help="Compare against an independently retained inventory")
    args = parser.parse_args()
    try:
        inventory = collect(args.prefix, args.manifest)
        data = encode(inventory)
        if args.output:
            output = args.output.resolve()
            require(not output.is_relative_to(args.prefix.resolve()),
                    "Inventory must be outside the installation prefix")
            with args.output.open("xb") as stream:
                stream.write(data)
        else:
            require(args.check.read_bytes() == data, "Inventory verification failed: bytes differ")
        print(f"Verified {inventory['fileCount']} files, "
              f"{len(inventory['exportedTargets'])} exported targets, "
              f"{len(inventory['externalLinkRequirements'])} external link requirements; "
              f"inventory SHA-256 {hashlib.sha256(data).hexdigest()}")
    except (OSError, UnicodeError, ValueError) as error:
        print(f"Installation inventory: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
