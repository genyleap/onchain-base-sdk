"""Exercise the pinned ENS and Unicode corpora against the native C++ implementation.

Inventory mode only inspects the data/profile projection; never reports conformance.
"""
import hashlib
import json
from pathlib import Path
import subprocess
import sys

CORPUS_SHA256 = "7b20fb69f190c07f8b59ff30aea4efcdc0fa592667ff1f7a2a1f7122743d089d"
SPEC_HASH = "4febc8f5d285cbf80d2320fb0c1777ac25e378eb72910c34ec963d0a4e319c84"
MAX_NAME = 255
MAX_LABEL = 63
MAX_RAW_BYTES = 128 * 1024


def has_control(text):
    return any(ord(ch) < 32 or 127 <= ord(ch) <= 159 for ch in text)


def prepare(path, raw_mode=False):
    raw = Path(path).read_bytes()
    if hashlib.sha256(raw).hexdigest() != CORPUS_SHA256:
        raise ValueError("Corpus does not match the pinned candidate fixture")
    entries = json.loads(raw)
    meta = entries[0]
    if (meta.get("name") != "version" or meta.get("version") != "1.11.1"
            or meta.get("spec_hash") != SPEC_HASH
            or not meta.get("unicode", "").startswith("17.0.0")):
        raise ValueError("Unexpected corpus metadata")
    cases = []
    counts = {"reference_valid": 0, "reference_invalid": 0, "profile_control": 0,
              "profile_output_size": 0, "excluded_raw_size": 0,
              "excluded_unencodable": 0}
    for index, entry in enumerate(entries[1:], 1):
        name = entry["name"]
        if not isinstance(name, str) or not isinstance(entry.get("error", False), bool):
            raise ValueError(f"Unexpected corpus entry {index}")
        try:
            encoded = name.encode("utf-8")
        except UnicodeEncodeError:
            if raw_mode:
                raise ValueError(f"Unencodable raw case {index}") from None
            counts["excluded_unencodable"] += 1
            continue
        if raw_mode:
            if len(encoded) > MAX_RAW_BYTES:
                raise ValueError(f"Raw fixture budget exceeded at entry {index}")
            if entry.get("error", False):
                counts["reference_invalid"] += 1
                expected = "invalid"
            else:
                norm = entry.get("norm", name)
                if not isinstance(norm, str):
                    raise ValueError(f"Unexpected normalized value at entry {index}")
                normalized = norm.encode("utf-8")
                if len(normalized) > MAX_RAW_BYTES:
                    raise ValueError(f"Raw output budget exceeded at entry {index}")
                counts["reference_valid"] += 1
                expected = "ok:" + normalized.hex()
            cases.append((index, encoded.hex(), expected))
            continue
        if len(encoded) > MAX_NAME:
            counts["excluded_raw_size"] += 1
            continue
        if entry.get("error", False):
            counts["reference_invalid"] += 1
            expected = "invalid"
        else:
            norm = entry.get("norm", name)
            if not isinstance(norm, str):
                raise ValueError(f"Unexpected normalized value at entry {index}")
            normalized = norm.encode("utf-8")
            if has_control(name):
                counts["profile_control"] += 1
                expected = "invalid"
            elif (len(normalized) > MAX_NAME
                  or any(len(label.encode("utf-8")) > MAX_LABEL for label in norm.split("."))):
                counts["profile_output_size"] += 1
                expected = "size"
            else:
                if (name and not norm) or has_control(norm) or (norm and "" in norm.split(".")):
                    raise ValueError(f"Unexpected reference output at entry {index}")
                counts["reference_valid"] += 1
                expected = "ok:" + normalized.hex()
        cases.append((index, encoded.hex(), expected))
    if sum(counts.values()) != len(entries) - 1:
        raise ValueError("Corpus coverage accounting mismatch")
    return cases, counts


def canonical(path, executable):
    raw = Path(path).read_bytes()
    if hashlib.sha256(raw).hexdigest() != "bd3bd94a831c2461c045424223b7057975336bfd83394bd455eefa0f0f472479":
        raise ValueError("Unicode corpus digest mismatch")
    rows = [row for group in json.loads(raw).values() for row in group]
    if len(rows) != 20034:
        raise ValueError("Unicode corpus row count mismatch")
    data = "".join(row[0].encode("utf-8").hex() + "\n" for row in rows)
    for mode, column in (("--nfd", 1), ("--nfc", 2)):
        result = subprocess.run([executable, mode], input=data, capture_output=True,
                                text=True, check=True, timeout=70)
        actual = result.stdout.splitlines()
        if len(actual) != len(rows):
            raise RuntimeError("Unicode output count mismatch")
        for index, (row, reply) in enumerate(zip(rows, actual, strict=True)):
            if reply != "ok:" + row[column].encode("utf-8").hex():
                raise RuntimeError(f"Unicode {mode} mismatch at row {index}")
        print(f"PASS {len(rows)}/{len(rows)} {mode} cases", flush=True)


def main():
    if len(sys.argv) == 4 and sys.argv[3] == "--canonical":
        canonical(sys.argv[1], sys.argv[2])
        return
    if len(sys.argv) not in (3, 4) or (len(sys.argv) == 4 and sys.argv[3] != "--raw"):
        raise SystemExit("usage: corpus.py CORPUS NATIVE_EXECUTABLE|--inventory [--raw|--canonical]")
    raw_mode = len(sys.argv) == 4
    profile = "raw" if raw_mode else "bounded"
    cases, counts = prepare(sys.argv[1], raw_mode)
    print(f"Corpus inventory: {len(cases)} {profile} cases; {counts}", flush=True)
    if sys.argv[2] == "--inventory":
        print("Inventory only; no provider execution or conformance claim.")
        return
    data = "".join(value + "\n" for _, value, _ in cases)
    command = [sys.argv[2]] + (["--raw"] if raw_mode else [])
    result = subprocess.run(command, input=data, capture_output=True,
                            text=True, check=True, timeout=150)
    replies = result.stdout.splitlines()
    if len(replies) != len(cases):
        raise RuntimeError("Native adapter returned wrong result count")
    for (index, _, expected), actual in zip(cases, replies, strict=True):
        if actual != expected:
            # Do not log untrusted Unicode or provider output.
            raise RuntimeError(f"Native adapter mismatch at corpus entry {index}")
    print(f"PASS {len(cases)}/{len(cases)} {profile} corpus cases; exclusions remain explicit.")


if __name__ == "__main__":
    main()
