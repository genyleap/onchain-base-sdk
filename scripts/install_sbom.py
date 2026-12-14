#!/usr/bin/env python3
"""Produce an explicitly incomplete CycloneDX 1.6 installation BOM.

The retained inventory and observed dependency labels are trusted inputs.
This does not resolve transitive dependencies or authenticate binaries.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

sys.dont_write_bytecode = True
from install_inventory import collect, encode, require

VERSION = re.compile(r'set\(PACKAGE_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"\)')
LABEL = re.compile(r"[A-Za-z0-9_.+:-]{1,128}")
ROOT = "sdk:installation"


def read_json(path):
    def unique(pairs):
        result = {}
        for key, value in pairs:
            require(key not in result, "Duplicate JSON property")
            result[key] = value
        return result
    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique)


def property_value(name, value):
    return {"name": "onchain-base-sdk:" + name, "value": value}


def reference(kind, name):
    return kind + ":" + hashlib.sha256(name.encode("utf-8")).hexdigest()


def package_version(prefix, inventory):
    paths = [file["path"] for file in inventory["files"]
             if Path(file["path"]).name == "OnchainBaseSdkConfigVersion.cmake"]
    require(len(paths) == 1, "Expected one installed SDK version file")
    path = prefix / paths[0]
    versions = [match[1] for line in path.read_text(encoding="utf-8").splitlines()
                if (match := VERSION.fullmatch(line))]
    require(len(versions) == 1, "Unsupported installed SDK version declaration")
    return versions[0]


def external_components(labels, required):
    require(isinstance(labels, dict) and set(labels) == set(required),
            "Observed labels must cover exactly the external CMake links")
    components = []
    for link in sorted(required):
        entry = labels[link]
        require(isinstance(entry, dict) and set(entry) == {"version", "observation"},
                "Invalid external dependency label")
        version = entry["version"]
        observation = entry["observation"]
        require(version is None or isinstance(version, str) and LABEL.fullmatch(version),
                "Invalid observed version label")
        require(isinstance(observation, str) and 0 < len(observation) <= 512 and
                all(32 <= ord(char) < 127 for char in observation),
                "Invalid observation description")
        component = {"type": "library", "bom-ref": reference("link", link), "name": link,
                     "properties": [property_value("kind", "CMake link requirement"),
                                    property_value("version-observation", observation),
                                    property_value("provenance-verified", "false")]}
        if version is not None:
            component["version"] = version
        components.append(component)
    return components


def build_bom(prefix, inventory, labels):
    version = package_version(prefix, inventory)
    external = external_components(labels, inventory["externalLinkRequirements"])
    modules = [{"type": "library", "bom-ref": reference("target", target["target"]),
                "name": target["target"], "version": version,
                "properties": [property_value("kind", "SDK exported CMake target")]}
               for target in inventory["exportedTargets"]]
    files = [{"type": "file", "bom-ref": reference("file", item["path"]),
              "name": item["path"],
              "hashes": [{"alg": "SHA-256", "content": item["sha256"]}],
              "properties": [property_value("bytes", str(item["bytes"]))]}
             for item in inventory["files"]]
    dependencies = [
        {"ref": reference("target", target["target"]),
         "dependsOn": [reference("target" if link.startswith("OnchainBaseSdk::") else "link", link)
                       for link in target["declaredLinks"]]}
        for target in inventory["exportedTargets"]]
    # No empty graph entries for unknown external dependencies: unknown is not none.
    return {"bomFormat": "CycloneDX", "specVersion": "1.6", "version": 1,
            "$schema": "https://cyclonedx.org/schema/bom-1.6.schema.json",
            "metadata": {"component": {"type": "library", "name": inventory["package"],
                                       "version": version, "bom-ref": ROOT,
                                       "components": modules + files},
                         "properties": [
                             property_value("inventory-sha256", hashlib.sha256(encode(inventory)).hexdigest()),
                             property_value("scope", "Installed files and direct declared CMake links only"),
                             property_value("provenance-verified", "false"),
                             property_value("license-review", "not performed"),
                             property_value("vulnerability-review", "not performed")]},
            "components": external, "dependencies": dependencies,
            "compositions": [{"aggregate": "incomplete", "assemblies": [ROOT],
                              "dependencies": [item["ref"] for item in dependencies]}]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", type=Path)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("inventory", type=Path)
    parser.add_argument("observations", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--output", type=Path)
    mode.add_argument("--check", type=Path)
    args = parser.parse_args()
    try:
        inventory = collect(args.prefix, args.manifest)
        require(args.inventory.read_bytes() == encode(inventory), "Retained inventory mismatch")
        labels = read_json(args.observations)
        bom = build_bom(args.prefix.resolve(), inventory, labels)
        data = encode(bom)
        if args.output:
            require(not args.output.resolve().is_relative_to(args.prefix.resolve()),
                    "BOM must be outside the installation prefix")
            with args.output.open("xb") as stream:
                stream.write(data)
        else:
            require(args.check.read_bytes() == data, "Retained BOM differs")
        print(f"Incomplete CycloneDX 1.6: {inventory['fileCount']} files, "
              f"{len(inventory['exportedTargets'])} SDK targets, "
              f"{len(labels)} external link requirements; SHA-256 {hashlib.sha256(data).hexdigest()}")
    except (OSError, UnicodeError, ValueError) as error:
        print(f"Installation BOM: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
