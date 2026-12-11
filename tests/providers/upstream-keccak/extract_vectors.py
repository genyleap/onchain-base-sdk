"""Extract only the pinned upstream vector table into the disposable build tree."""
import json
import re
import subprocess
import sys
from pathlib import Path

source, output = map(Path, sys.argv[1:])
pin = "83bd5ad51acf7d7fdba215347cc805d51a194d2b"


def git(*args):
    return subprocess.check_output(["git", "-C", str(source), *args], text=True).strip()


if git("rev-parse", "HEAD") != pin or git("status", "--porcelain"):
    raise SystemExit("Expected clean, exact ethash 1.1.0 checkout")

text = (source / "test/unittests/test_keccak.cpp").read_text(encoding="utf-8")
match = re.search(r"static const char\* test_text\s*=\s*((?:\s*\"[^\"\\]*\"\s*)+);", text)
if not match:
    raise SystemExit("Upstream text format changed")
payload = "".join(json.loads(part) for part in re.findall(r'"[^"\\]*"', match[1]))
table = text.split("static keccak_test_case test_cases[] = {", 1)[1].split("};", 1)[0]
rows = re.findall(r'\{\s*(\d+)\s*,\s*"([0-9a-f]{64})"\s*,\s*"([0-9a-f]{128})"\s*\}', table)
if [int(row[0]) for row in rows] != list(range(167)) or len(payload.encode("ascii")) != 166:
    raise SystemExit("Unexpected upstream vector count or payload length")
header = [
    "// Derived from ethash v1.1.0 test/unittests/test_keccak.cpp.",
    "// Copyright 2018 Pawel Bylica. Licensed under Apache-2.0.",
    "// Generated only in build tree; not redistributed with SDK.",
    "constexpr auto payload = std::string_view{" + json.dumps(payload) + "};",
    "constexpr std::array vectors{",
]
header.extend('    Vector{' + n + ', "' + h256 + '", "' + h512 + '"},' for n, h256, h512 in rows)
header.append("};")
output.write_text("\n".join(header) + "\n", encoding="utf-8")
print(f"Extracted {len(rows)} pinned upstream vector pairs")
