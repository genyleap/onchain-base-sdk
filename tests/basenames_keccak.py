"""Compare SDK Keccak with frozen independent Cast and OpenSSL vectors."""

import json
from pathlib import Path
import subprocess
import sys

fixture = Path(__file__).resolve().parent / "fixtures" / "basenames_namehash.json"
vectors = json.loads(fixture.read_text(encoding="utf-8"))["vectors"]
assert len(vectors) == 6
for entry in vectors:
    subprocess.run([sys.argv[1], "hash", entry["name"], entry["node"]],
                   check=True, timeout=10)
    if entry["name"].endswith(".reverse"):
        account, coin, _ = entry["name"].split(".")
        chain = {"80002105": "8453", "80014a34": "84532"}[coin]
        subprocess.run([sys.argv[1], "reverse", "0x" + account, chain, entry["node"]],
                       check=True, timeout=10)
extended = fixture.with_name("basenames_extended_namehash.json")
extended_vectors = json.loads(extended.read_text(encoding="utf-8"))["vectors"]
assert len(extended_vectors) == 5
for entry in extended_vectors:
    subprocess.run([sys.argv[1], "extended", entry["name"], entry["node"]],
                   check=True, timeout=10)
utf8 = fixture.with_name("basenames_utf8_namehash.json")
utf8_vectors = json.loads(utf8.read_text(encoding="utf-8"))["vectors"]
assert len(utf8_vectors) == 3
for entry in utf8_vectors:
    subprocess.run([sys.argv[1], "utf8", entry["name"], entry["node"]],
                   check=True, timeout=10)
# The canonical digest comes from the existing independent fixture, not the SDK.
accent = next(entry for entry in utf8_vectors if entry["name"] == "\u00e9.base.eth")
for alias in ("e\u0301.base.eth", "\u00c9.BASE.ETH"):
    subprocess.run([sys.argv[1], "normalize-hash", alias, accent["name"], accent["node"]],
                   check=True, timeout=10)
print("SDK real Keccak: 6 strict, 2 reverse-node, 5 extended, 3 native UTF-8 "
      "and 2 explicit normalization comparisons passed.")
