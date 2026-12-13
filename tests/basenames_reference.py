"""Reproduce frozen Basenames namehash vectors with the pinned offline Cast oracle."""

import json
from pathlib import Path

from support.isolated_evm import IMAGE, command, require


def main():
    path = Path(__file__).resolve().parent / "fixtures" / "basenames_namehash.json"
    fixture = json.loads(path.read_text(encoding="utf-8"))
    require(fixture["image"] == IMAGE, "Oracle image differs from frozen fixture")
    vectors = fixture["vectors"]
    require(len(vectors) == 6, "Unexpected reference vector count")
    require(len({entry["name"] for entry in vectors}) == len(vectors),
            "Duplicate reference names")
    require(len({entry["node"] for entry in vectors}) == len(vectors),
            "Duplicate reference nodes")

    for entry in vectors:
        actual = command(
            "docker", "run", "--rm", "--pull", "never", "--network", "none",
            "--read-only", "--cap-drop", "ALL", "--security-opt",
            "no-new-privileges", "--user", "65534:65534", "--memory", "256m",
            "--cpus", "1", "--pids-limit", "64", "--entrypoint", "cast",
            IMAGE, "namehash", entry["name"]).strip()
        require(actual == entry["node"], "Namehash mismatch: " + entry["name"])
        print("PASS", entry["name"])

    print(f"Offline Cast reference vectors: {len(vectors)}/{len(vectors)}")


if __name__ == "__main__":
    main()
