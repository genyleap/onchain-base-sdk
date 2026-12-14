#!/usr/bin/env python3
"""Validate the development BOM against a pinned, explicitly provisioned schema.

No network retrieval or package installation. Validation proves schema
conformance only, not complete dependency coverage or trusted provenance.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
from install_sbom import read_json
from install_inventory import require

SCHEMAS = {
    "bom-1.6.schema.json": "18f57f7482593bad9f21b4feed09084640cbeff419d62ad5090c5ceccca5b37d",
    "spdx.schema.json": "c41917196639055e9f9670811bac23ef777732144f3ff5a2f39686f61580dbe6",
    "jsf-0.82.schema.json": "8bae002c25e723db7ee1f26afde680ae1a2b1a8f6b4b4b0fd65dc3becb090aae",
}
BASE = "http://cyclonedx.org/schema/"


def deny_remote(uri):
    raise ValueError("Schema reference outside pinned local set")


def validate(bom, directory):
    # Optional verification tool only; no production or automatic dependency.
    from jsonschema import Draft7Validator, RefResolver

    store = {}
    for name, digest in SCHEMAS.items():
        data = (directory / name).read_bytes()
        require(hashlib.sha256(data).hexdigest() == digest,
                f"Pinned schema digest mismatch: {name}")
        schema = json.loads(data)
        require(schema.get("$id") == BASE + name, "Unexpected schema identifier")
        store[BASE + name] = schema
    root = store[BASE + "bom-1.6.schema.json"]
    Draft7Validator.check_schema(root)
    resolver = RefResolver.from_schema(
        root, store=store,
        handlers={scheme: deny_remote for scheme in ("http", "https", "file")})
    Draft7Validator(root, resolver=resolver).validate(bom)
    require(bom.get("bomFormat") == "CycloneDX" and bom.get("specVersion") == "1.6",
            "Unexpected BOM format or version")
    require(any(item.get("aggregate") == "incomplete"
                for item in bom.get("compositions", [])),
            "Development BOM must preserve incomplete composition")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bom", type=Path)
    parser.add_argument("schema_directory", type=Path)
    args = parser.parse_args()
    try:
        from jsonschema.exceptions import ValidationError, SchemaError, RefResolutionError
    except ImportError:
        print("Optional jsonschema verification package unavailable", file=sys.stderr)
        return 1
    try:
        validate(read_json(args.bom), args.schema_directory)
    except (OSError, ValueError, ValidationError, SchemaError, RefResolutionError) as error:
        # Do not echo arbitrary instance contents from a failing schema validator.
        print(f"Schema verification failed: {type(error).__name__}", file=sys.stderr)
        return 1
    print("Pinned CycloneDX 1.6.2 JSON schema PASS; incomplete composition retained")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
