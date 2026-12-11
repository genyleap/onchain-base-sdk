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

# A CMake-generated standard-library leaf is not an SDK dependency.
# Synthetic target dependencies and other unexpected target names remain visible.
import importlib.util

spec = importlib.util.spec_from_file_location(
    "build_architecture", root / "scripts/check-build-architecture.py")
checker = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checker)
with tempfile.TemporaryDirectory() as directory:
    fixture = Path(directory)
    replies = fixture / ".cmake/api/v1/reply"
    replies.mkdir(parents=True)

    def write(name, content):
        (replies / name).write_text(json.dumps(content), encoding="utf-8")

    write("index-0.json", {"objects": [
        {"kind": "codemodel", "version": {"major": 2}, "jsonFile": "model.json"}]})
    targets = [
        {"name": "sdk", "id": "sdk-id", "jsonFile": "sdk.json"},
        {"name": "@cmake_cxx_std@synth_0", "id": "std-id", "jsonFile": "std.json"},
        {"name": "unexpected", "id": "other-id", "jsonFile": "other.json"},
    ]
    write("model.json", {"configurations": [{"name": "Debug", "targets": targets}]})
    write("sdk.json", {"dependencies": [{"id": "std-id"}, {"id": "other-id"}]})
    write("std.json", {})
    write("other.json", {})
    graph = checker.codemodel_graph(fixture, {"sdk": []}, "Debug")
    if graph != {"sdk": {"unexpected"}}:
        raise SystemExit("Synthetic standard-library leaf normalization failed")
    write("std.json", {"dependencies": [{"id": "other-id"}]})
    try:
        checker.codemodel_graph(fixture, {"sdk": []}, "Debug")
    except ValueError as error:
        if "Unexpected dependencies" not in str(error):
            raise
    else:
        raise SystemExit("Synthetic target hid an unexpected dependency")
print("Generated standard-library leaf normalization and rejection verified.")
