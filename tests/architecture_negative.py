"""Exercise rejection using the actual build graph and a lexical fixture."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
build = Path(sys.argv[1]).resolve()
policy = json.loads((root / "architecture.json").read_text())
policy["targets"]["onchain_core_tests"] = []
policy["consumer_imports"]["@consumer"] = []

with tempfile.TemporaryDirectory() as directory:
    scratch = Path(directory)
    manifest = scratch / "architecture.json"
    manifest.write_text(json.dumps(policy))
    result = subprocess.run(
        [sys.executable, str(root / "scripts/check-build-architecture.py"),
         str(manifest), str(build), "--config", "Debug", *sys.argv[2:]],
        capture_output=True, text=True, timeout=30)
    expected = [
        "codemodel: forbidden edge onchain_core_tests -> onchain_core",
        "compiler scan: forbidden edge @consumer -> onchain.core",
    ]
    if result.returncode != 1 or not all(x in result.stdout for x in expected):
        raise SystemExit(result.stdout + result.stderr or "Actual graph rejection failed")
    manifest.write_text(json.dumps({
        "prefix": "onchain.", "sources": ["*.cppm"],
        "modules": {"onchain.core": [], "onchain.base": ["onchain.core"]}
    }))
    (scratch / "core.cppm").write_text(
        "export module onchain.core;\nimport onchain.base;\n")
    (scratch / "base.cppm").write_text(
        "export module onchain.base;\nimport onchain.core;\n")
    result = subprocess.run(
        [sys.executable, str(root / "scripts/check-architecture.py"), str(manifest)],
        capture_output=True, text=True, timeout=30)
    if (result.returncode != 1 or "forbidden edge: onchain.core -> onchain.base" not in result.stdout
            or "cycle involving" not in result.stdout):
        raise SystemExit(result.stdout + result.stderr or "Lexical rejection failed")
print("Actual target/import violations and lexical forbidden edge/cycle rejected.")
