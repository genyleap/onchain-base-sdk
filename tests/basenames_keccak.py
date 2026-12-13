"""Compare the SDK's real Keccak adapter with the frozen independent Cast vectors."""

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
print("SDK real Keccak: 6 namehash and 2 reverse-node comparisons passed.")
