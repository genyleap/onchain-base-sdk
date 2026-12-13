#!/usr/bin/env python3
# Derived from ai-for-modern-cpp 6f8e24ec1d88320402a7d39d8b9fef4a5063cdbf.
"""Check scoped CMake codemodel and P1689 compiler dependency scan evidence."""
import argparse
import json
import re
from pathlib import Path


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def compare(graph, allowed, label):
    errors = []
    for owner in sorted(allowed.keys() - graph.keys()):
        errors.append(f"{label}: missing evidence for {owner}")
    for owner, dependencies in sorted(graph.items()):
        if owner not in allowed:
            errors.append(f"{label}: unknown owner {owner}")
            continue
        for dep in sorted(dependencies - set(allowed[owner])):
            errors.append(f"{label}: forbidden edge {owner} -> {dep}")
    active, complete = set(), set()

    def visit(owner):
        if owner in active:
            errors.append(f"{label}: cycle involving {owner}")
            return
        if owner in complete:
            return
        active.add(owner)
        for dependency in sorted(graph.get(owner, set())):
            if dependency in graph:
                visit(dependency)
        active.remove(owner)
        complete.add(owner)

    for owner in sorted(graph):
        visit(owner)
    return errors


def codemodel_graph(build, allowed, config, disabled=()):
    replies = build / ".cmake/api/v1/reply"
    indexes = sorted(replies.glob("index-*.json"))
    if not indexes:
        raise ValueError("Missing CMake File API index; configure first")
    index = read(indexes[-1])
    objects = [obj for obj in index["objects"] if obj["kind"] == "codemodel"
               and obj["version"]["major"] == 2]
    if len(objects) != 1:
        raise ValueError("Expected exactly one codemodel v2")
    configurations = read(replies / objects[0]["jsonFile"])["configurations"]
    if len(configurations) != 1:
        raise ValueError("Multi-config scanner evidence is not supported; use a single-config build")
    if config is not None:
        configurations = [c for c in configurations if c["name"] == config]
    if len(configurations) != 1:
        raise ValueError("Specify the exact built configuration")
    targets = configurations[0]["targets"]
    names = {t["id"]: t["name"] for t in targets}
    by_name = {t["name"]: t["id"] for t in targets}
    if len(names) != len(targets) or len(by_name) != len(targets):
        raise ValueError("Ambiguous codemodel target identity")
    data = {t["id"]: read(replies / t["jsonFile"]) for t in targets}
    raw = {key: {dep["id"] for dep in value.get("dependencies", [])}
           for key, value in data.items()}

    def module_sources(key):
        value = data[key]
        sets = value.get("fileSets", [])
        return {source["path"] for source in value.get("sources", [])
                if any(sets[index]["type"] == "CXX_MODULES"
                       for index in source.get("fileSetIndexes", []))}

    # CMake 4.5 may generate separate BMI variants for different compile
    # options. Normalize only verified copies of existing interface sources.
    std = set()
    copies = {}
    for key, name in names.items():
        if name in disabled:
            raise ValueError(f"Disabled profile target present: {name}")
        if re.fullmatch(r"@cmake_cxx_std@synth_[0-9]+", name):
            if raw[key]:
                raise ValueError("Unexpected dependencies on CMake standard-library synthetic target")
            if name != "@cmake_cxx_std@synth_0":
                baseline = by_name.get("@cmake_cxx_std@synth_0")
                if (baseline is None or data[key].get("type") != "INTERFACE_LIBRARY"
                        or data[baseline].get("type") != "INTERFACE_LIBRARY"
                        or not module_sources(key)
                        or module_sources(key) != module_sources(baseline)
                        or {s["path"] for s in data[key].get("sources", [])} != module_sources(key)):
                    raise ValueError(f"Unexpected standard-library BMI variant: {name}")
            std.add(key)
            continue
        match = re.fullmatch(r"(.+)@synth_[0-9]+", name)
        if not match:
            continue
        owner = match[1]
        original = by_name.get(owner)
        if (owner not in allowed or owner in disabled or original is None
                or original not in raw[key]
                or data[key].get("type") != "INTERFACE_LIBRARY"
                or not module_sources(key)
                or module_sources(key) != module_sources(original)
                or {s["path"] for s in data[key].get("sources", [])} != module_sources(key)):
            raise ValueError(f"Unexpected synthetic BMI owner or sources: {name}")
        copies[key] = original

    def normalize(key):
        # A synthetic interface must not replace or conceal an actual edge.
        for dep in raw[key] & copies.keys():
            if copies[dep] not in raw[key]:
                raise ValueError(f"Missing original dependency: {names[key]} -> {names[dep]}")
        return {copies.get(dep, dep) for dep in raw[key] - std}

    # Inspect every generated copy, including copies not referenced by an
    # SDK consumer. Reject new dependencies and cycles instead of hiding them.
    for key, original in copies.items():
        if normalize(key) - {original} != normalize(original):
            raise ValueError(f"Synthetic BMI dependency mismatch: {names[key]}")
        # Compare actual compiler scan evidence too: identical source paths
        # alone cannot exclude imports selected by different compile options.
        def signatures(paths):
            result = set()
            for path in paths:
                report = read(path)
                if (type(report.get("version")) is not int
                        or report["version"] not in (0, 1)
                        or type(report.get("revision")) is not int
                        or report["revision"] != 0 or not report.get("rules")):
                    raise ValueError(f"Invalid synthetic BMI scan evidence: {path}")
                result.add(tuple(scan_signature(report["rules"])))
            return result

        original_dir = build / "CMakeFiles" / f"{names[original]}.dir"
        expected = set()
        for source in module_sources(original):
            paths = [original_dir / (source + suffix)
                     for suffix in (".o.ddi", ".obj.ddi", ".ddi")]
            observed = signatures(path for path in paths if path.is_file())
            if len(observed) != 1:
                raise ValueError(f"Missing or conflicting original BMI scan: {source}")
            expected.update(observed)
        copy_dir = build / "CMakeFiles" / f"{names[key]}.dir"
        if signatures(copy_dir.rglob("*.ddi")) != expected:
            raise ValueError(f"Synthetic BMI compiler scan mismatch: {names[key]}")
    active, complete = set(), set()

    def visit_copy(key):
        if key in active:
            raise ValueError(f"Synthetic BMI cycle: {names[key]}")
        if key in complete:
            return
        active.add(key)
        for dep in raw[key] & copies.keys():
            visit_copy(dep)
        active.remove(key)
        complete.add(key)

    for key in copies:
        visit_copy(key)

    return {name: {names[dep] for dep in normalize(key)}
            for key, name in names.items() if name in allowed}


def scan_source(relative, version):
    # CMake/Ninja scan outputs: Clang uses object suffixes; GCC also emits
    # source.ddi on Darwin. Normalize only these exact suffixes.
    suffixes = (".o.ddi", ".obj.ddi") + ((".ddi",) if version == 0 else ())
    for suffix in suffixes:
        if relative.endswith(suffix):
            return relative.removesuffix(suffix)
    raise ValueError(f"Unsupported compiler scan suffix: {relative}")


def scan_signature(rules):
    # Compare the complete module dependency evidence, not compiler-specific
    # primary-output paths or JSON ordering.
    return sorted(json.dumps({
        "provides": sorted(rule.get("provides", []),
                           key=lambda entry: json.dumps(entry, sort_keys=True)),
        "requires": sorted(rule.get("requires", []),
                           key=lambda entry: json.dumps(entry, sort_keys=True)),
    }, sort_keys=True) for rule in rules)


def scanner_graph(build, mapping, implementation_units, private_partitions=None):
    private_partitions = private_partitions or {}
    graph = {}
    for target, expected_owner in mapping.items():
        # CMake/Ninja scan data layout; scope to each named target only.
        scans = sorted((build / "CMakeFiles" / f"{target}.dir").rglob("*.ddi"))
        if not scans:
            raise ValueError(f"Missing compiler scan for {target}; build first")
        found = False
        interface_found = False
        observed_implementations = set()
        observed_partitions = set()
        observed_scans = {}
        partitions = {name: item for name, item in private_partitions.items()
                      if item['target'] == target}
        for path in scans:
            data = read(path)
            # GCC emits version 0/revision 0; Clang emits version 1/revision 0.
            # Both expose the same logical-name provides/requires fields used here.
            version = data.get("version")
            revision = data.get("revision")
            rules = data.get("rules")
            if (type(version) is not int or version not in (0, 1)
                    or type(revision) is not int or revision != 0
                    or not isinstance(rules, list) or not rules):
                raise ValueError(
                    f"Unsupported P1689 scan (version={version}, revision={revision}): {path}")
            relative = path.relative_to(build / "CMakeFiles" / f"{target}.dir").as_posix()
            source = scan_source(relative, version)
            suffix = relative[len(source):]
            signature = scan_signature(rules)
            previous = observed_scans.get(source)
            if previous is not None:
                old_suffix, old_version, old_signature = previous
                # GCC/Darwin can emit both source.ddi and source.o.ddi for one
                # translation unit. Accept only the observed pair, with the
                # same complete dependency evidence. All other repeats fail.
                if ({old_suffix, suffix} != {".ddi", ".o.ddi"}
                        or old_version != 0 or version != 0):
                    raise ValueError(f"Duplicate implementation scan: {path}")
                if signature != old_signature:
                    raise ValueError(f"Conflicting GCC scan reports for {source}: {path}")
                observed_scans[source] = ("paired", 0, signature)
                print(f"Equivalent GCC scan pair: {target}/{source}")
                continue
            observed_scans[source] = (suffix, version, signature)
            for rule in rules:
                provides = {v["logical-name"] for v in rule.get("provides", [])}
                dependencies = {v["logical-name"] for v in rule.get("requires", [])}
                for dependency in dependencies & private_partitions.keys():
                    if (dependency not in partitions
                            or source not in partitions[dependency]["importers"]):
                        raise ValueError(f"Forbidden private partition import: {path} -> {dependency}")
                expected_partitions = {name for name, item in partitions.items()
                                       if source in item["importers"]}
                if not expected_partitions <= dependencies:
                    raise ValueError(f"Missing private partition import: {path}")
                dependencies -= partitions.keys()
                provided_partition = provides & partitions.keys()
                if provided_partition:
                    if len(provides) != 1:
                        raise ValueError(f"Ambiguous private partition provider: {path}")
                    name = next(iter(provided_partition))
                    if (source != partitions[name]["source"] or name in observed_partitions
                            or any(v.get("is-interface") is not False for v in rule.get("provides", []))):
                        raise ValueError(f"Unexpected private partition provider: {path}")
                    observed_partitions.add(name)
                    graph.setdefault(expected_owner, set()).update(dependencies)
                    found = True
                    continue
                if expected_owner.startswith("@"):
                    if provides:
                        raise ValueError(f"Unexpected module provider in consumer: {path}")
                elif provides == {expected_owner}:
                    if interface_found:
                        raise ValueError(f"Duplicate module provider: {path}")
                    interface_found = True
                else:
                    # Normalize only declared implementation units requiring
                    # their own primary interface.
                    units = implementation_units.get(target, [])
                    if provides or units.count(source) != 1 or expected_owner not in dependencies:
                        raise ValueError(f"Unexpected module owner in {path}: {provides}")
                    if source in observed_implementations:
                        raise ValueError(f"Duplicate implementation scan: {path}")
                    observed_implementations.add(source)
                    dependencies.remove(expected_owner)
                    graph.setdefault(expected_owner, set()).update(dependencies)
                    found = True
                    continue
                found = True
                graph.setdefault(expected_owner, set()).update(dependencies)
        if not found:
            raise ValueError(f"No scanner rules for {target}")
        if not expected_owner.startswith("@") and not interface_found:
            raise ValueError(f"No interface provider for {target}")
        if observed_partitions != set(partitions):
            raise ValueError(f"Missing private partition scan for {target}")
        if observed_implementations != set(implementation_units.get(target, [])):
            raise ValueError(f"Missing implementation scan for {target}")
    return graph


def configured_system(build):
    systems = set()
    for path in (build / "CMakeFiles").glob("*/CMakeSystem.cmake"):
        systems.update(re.findall(r'^set\(CMAKE_SYSTEM_NAME "([^"]+)"\)$',
                                  path.read_text(encoding="utf-8"), re.M))
    if len(systems) != 1:
        raise ValueError("Missing or ambiguous configured target system")
    return next(iter(systems))


def verify(build, manifest, config, selected_profiles=()):
    targets = dict(manifest["targets"])
    modules = manifest["modules"] | manifest.get("consumer_imports", {})
    mapping = dict(manifest["scanner_targets"])
    implementations = dict(manifest.get("implementation_units", {}))
    if set(mapping) != set(targets) or set(mapping.values()) != set(modules):
        raise ValueError("Target and scanner policy owners must match exactly")
    profiles = manifest.get("optional_profiles", {})
    if not set(selected_profiles) <= set(profiles):
        raise ValueError(f"Unknown architecture profile: {selected_profiles}")
    optional = [target for group in profiles.values() for target in group]
    if len(optional) != len(set(optional)) or not set(optional) <= set(targets):
        raise ValueError("Invalid optional profile target ownership")
    enabled = {target for name in selected_profiles for target in profiles[name]}
    disabled = set(optional) - enabled
    for target in disabled:
        del targets[target]
        del modules[mapping.pop(target)]
        implementations.pop(target, None)
    conditional = manifest.get("platform_implementation_units", {})
    for target, choices in conditional.items():
        if target not in manifest["targets"]:
            raise ValueError(f"Unknown platform implementation owner: {target}")
        if target not in targets:
            continue
        system = configured_system(build)
        if system not in choices:
            raise ValueError(f"No implementation policy for {target} on {system}")
        implementations[target] = implementations.get(target, []) + choices[system]
    partitions = manifest.get("private_partitions", {})
    for name, item in partitions.items():
        if (item["target"] not in manifest["scanner_targets"]
                or name.split(":", 1)[0] != manifest["scanner_targets"][item["target"]]):
            raise ValueError(f"Invalid private partition owner: {name}")
    actual_targets = codemodel_graph(build, targets, config, disabled)
    actual_modules = scanner_graph(build, mapping, implementations,
                                  {name: item for name, item in partitions.items()
                                   if item["target"] in targets})
    errors = compare(actual_targets, targets, "codemodel")
    errors.extend(compare(actual_modules, modules, "compiler scan"))
    for name, deps in sorted(actual_targets.items()):
        print(f"Target {name} -> {', '.join(sorted(deps)) or '(none)'}")
    for name, deps in sorted(actual_modules.items()):
        print(f"Import {name} -> {', '.join(sorted(deps)) or '(none)'}")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("build", type=Path)
    parser.add_argument("--config")
    parser.add_argument("--profile", action="append", default=[])
    args = parser.parse_args()
    try:
        errors = verify(args.build, read(args.manifest), args.config, args.profile)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"NOT VERIFIED: {error}")
        return 1
    for error in errors:
        print(error)
    if not errors:
        print("CMake codemodel and compiler scan boundaries verified for declared scope.")
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
