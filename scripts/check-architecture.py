#!/usr/bin/env python3
# Derived from ai-for-modern-cpp 6f8e24ec1d88320402a7d39d8b9fef4a5063cdbf.
"""Check declared module import boundaries in a scoped, explicit manifest."""
import argparse
import json
import re
from pathlib import Path

MODULE = re.compile(r"(?m)^\s*(?:export\s+)?module\s+([\w.:]+)\s*;")
IMPORT = re.compile(r"(?m)^\s*(?:export\s+)?import\s+([\w.:]+)\s*;")
# Mask comments and string literals, including raw strings, before scanning.
MASK = re.compile(r'R"(?P<d>[^ ()\\\t\r\n]{0,16})\(.*?\)(?P=d)"|/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)


def validate(graph, allowed):
    errors = []
    for owner, deps in graph.items():
        for dep in deps:
            if dep not in allowed.get(owner, []):
                errors.append(f"forbidden edge: {owner} -> {dep}")
    active, complete = set(), set()

    def visit(node):
        if node in active:
            errors.append(f"cycle involving {node}")
            return
        if node in complete:
            return
        active.add(node)
        for dep in graph.get(node, set()):
            if dep in graph:
                visit(dep)
        active.remove(node)
        complete.add(node)

    for node in sorted(graph):
        visit(node)
    return errors


def inspect(root, manifest):
    allowed = manifest["modules"]
    prefix = manifest["prefix"]
    graph = {name: set() for name in allowed}
    found = set()
    partitions = manifest.get("private_partitions", {})
    partition_sources = set()
    errors = []
    files = sorted({p for glob in manifest["sources"] for p in root.glob(glob)})
    if not files:
        return ["no source files matched manifest"]
    for path in files:
        code = MASK.sub(lambda m: "\n" * m.group().count("\n") + " ", path.read_text())
        owner_match = MODULE.search(code)
        if not owner_match:
            errors.append(f"missing named module: {path}")
            continue
        owner = owner_match.group(1)
        relative = path.relative_to(root).as_posix()
        primary = owner.split(":", 1)[0]
        if owner in partitions:
            if relative != partitions[owner]["source"] or re.search(
                    r"(?m)^\s*export\s+module\s+", code):
                errors.append(f"invalid private partition provider: {relative}")
            partition_sources.add(owner)
            owner = primary
        else:
            found.add(owner)
        if owner not in allowed:
            errors.append(f"unknown owner: {owner}")
            continue
        for dep in IMPORT.findall(code):
            resolved = primary + dep if dep.startswith(":") else dep
            if resolved in partitions:
                if (primary != resolved.split(":", 1)[0]
                        or relative not in partitions[resolved]["importers"]
                        or re.search(r"(?m)^\s*export\s+import\s+" + re.escape(dep) + r"\s*;", code)):
                    errors.append(f"forbidden private partition import: {relative} -> {resolved}")
                continue
            if dep.startswith(":"):
                errors.append(f"unknown partition import: {relative} -> {dep}")
            elif dep.startswith(prefix):
                graph[owner].add(dep)
                if dep not in allowed:
                    errors.append(f"unknown dependency: {dep}")
    errors.extend(f"missing private partition: {name}" for name in sorted(set(partitions) - partition_sources))
    errors.extend(f"missing source owner: {name}" for name in sorted(set(allowed) - found))
    for owner, deps in allowed.items():
        errors.extend(f"unknown allowed dependency: {owner} -> {dep}" for dep in deps if dep not in allowed)
    return errors + validate(graph, allowed)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    args = parser.parse_args()
    manifest = json.loads(args.manifest.read_text())
    errors = inspect(args.manifest.parent, manifest)
    for error in errors:
        print(error)
    if not errors:
        print("Declared module import boundaries verified (lexical scope only).")
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
