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

# Reproduce CMake's target-local compiler-option BMI variants. Verify source
# ownership, paired original edges, and the complete original dependency set.
with tempfile.TemporaryDirectory() as directory:
    fixture = Path(directory)
    replies = fixture / ".cmake/api/v1/reply"
    replies.mkdir(parents=True)

    def write(name, content):
        (replies / name).write_text(json.dumps(content), encoding="utf-8")

    def target(name, sources=(), deps=(), kind="INTERFACE_LIBRARY"):
        return {"type": kind, "fileSets": [{"type": "CXX_MODULES"}],
                "sources": [{"path": path, "fileSetIndexes": [0]} for path in sources],
                "dependencies": [{"id": dep} for dep in deps]}

    std0, std1 = "@cmake_cxx_std@synth_0", "@cmake_cxx_std@synth_1"
    core_copy, rpc_copy = "core@synth_0", "rpc@synth_0"
    std_sources = ("/compiler/std.cc", "/compiler/std.compat.cc")
    objects = {
        std0: target(std0, std_sources),
        std1: target(std1, std_sources),
        "core": target("core", ["src/core.cppm"], [std0], "STATIC_LIBRARY"),
        "rpc": target("rpc", ["src/rpc.cppm"], ["core", std0], "STATIC_LIBRARY"),
        core_copy: target(core_copy, ["src/core.cppm"], ["core", std1]),
        rpc_copy: target(rpc_copy, ["src/rpc.cppm"], ["rpc", "core", core_copy, std1]),
        "consumer": target("consumer", deps=["rpc", "core", rpc_copy, core_copy, std1],
                           kind="EXECUTABLE"),
        "unexpected": target("unexpected"),
    }
    allowed = {"core": [], "rpc": ["core"], "consumer": ["core", "rpc"]}
    expected = {name: set(deps) for name, deps in allowed.items()}
    write("index-0.json", {"objects": [
        {"kind": "codemodel", "version": {"major": 2}, "jsonFile": "model.json"}]})

    def graph():
        write("model.json", {"configurations": [{"name": "Debug", "targets": [
            {"name": name, "id": name, "jsonFile": name + ".json"}
            for name in objects]}]})
        for name, content in objects.items():
            write(name + ".json", content)
        return checker.codemodel_graph(fixture, allowed, "Debug")

    def reject_variant(name, value, diagnostic):
        original = objects.get(name)
        objects[name] = value
        try:
            graph()
        except ValueError as error:
            if diagnostic not in str(error):
                raise
        else:
            raise SystemExit(f"Accepted invalid BMI variant: {name}")
        finally:
            if original is None:
                del objects[name]
            else:
                objects[name] = original

    def scan(owner, name, module, imports=()):
        path = fixture / "CMakeFiles" / (owner + ".dir") / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps({"version": 0, "revision": 0, "rules": [{
            "provides": [{"logical-name": module, "is-interface": True}],
            "requires": [{"logical-name": dep} for dep in imports],
        }]}), encoding="utf-8")
        return path

    scan("core", "src/core.cppm.o.ddi", "onchain.core")
    scan("rpc", "src/rpc.cppm.o.ddi", "onchain.rpc", ["onchain.core"])
    scan(core_copy, "core.bmi.ddi", "onchain.core")
    scan(rpc_copy, "rpc.bmi.ddi", "onchain.rpc", ["onchain.core"])
    if graph() != expected:
        raise SystemExit("Synthetic SDK BMI normalization failed")
    scan(rpc_copy, "rpc.bmi.ddi", "onchain.rpc", ["onchain.unexpected"])
    try:
        graph()
    except ValueError as error:
        if "Synthetic BMI compiler scan mismatch" not in str(error):
            raise
    else:
        raise SystemExit("Synthetic BMI scan hid an unexpected import")
    scan(rpc_copy, "rpc.bmi.ddi", "onchain.rpc", ["onchain.core"])
    reject_variant(std1, target(std1, ["src/core.cppm"]),
                   "Unexpected standard-library BMI variant")
    reject_variant(std1, target(std1, std_sources, ["unexpected"]),
                   "Unexpected dependencies")
    reject_variant(core_copy, target(core_copy, ["src/rpc.cppm"], ["core"]),
                   "Unexpected synthetic BMI owner or sources")
    reject_variant(core_copy, target(core_copy, ["src/core.cppm"], [std1]),
                   "Unexpected synthetic BMI owner or sources")
    reject_variant(core_copy, target(core_copy, ["src/core.cppm"], ["core", "unexpected"]),
                   "Synthetic BMI dependency mismatch")
    reject_variant(rpc_copy, target(rpc_copy, ["src/rpc.cppm"], ["rpc", core_copy]),
                   "Missing original dependency")
    reject_variant("consumer", target("consumer", deps=[rpc_copy, std1]),
                   "Missing original dependency")
    reject_variant("unexpected@synth_0", target("unexpected@synth_0", ["src/core.cppm"],
                                              ["unexpected"]),
                   "Unexpected synthetic BMI owner or sources")
    reject_variant(core_copy, target(core_copy, ["src/core.cppm"], ["core", core_copy]),
                   "Synthetic BMI cycle")
    # Normalized dependencies remain subject to the original manifest.
    allowed["consumer"] = ["rpc"]
    if "codemodel: forbidden edge consumer -> core" not in checker.compare(
            graph(), allowed, "codemodel"):
        raise SystemExit("Synthetic BMI normalization weakened the manifest")
print("Synthetic SDK BMI source ownership, dependency parity and cycle rejection verified.")


# A private implementation partition is visible only to its declared source owners.
with tempfile.TemporaryDirectory() as directory:
    fixture = Path(directory)
    partition = "onchain.journal:backend"
    private = {partition: {"target": "journal", "source": "backend.cppm",
                           "importers": ["journal.cpp", "platform/posix.cpp",
                                         "platform/windows.cpp"]}}
    implementations = {"journal": ["journal.cpp", "platform/posix.cpp"]}
    mapping = {"journal": "onchain.journal"}
    base = fixture / "CMakeFiles/journal.dir"

    def ddi(source, provides=(), requires=(), interface=True):
        path = base / (source + ".o.ddi")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps({
            "version": 1, "revision": 0, "rules": [{
                "provides": [{"logical-name": name, "is-interface": interface}
                             for name in provides],
                "requires": [{"logical-name": name} for name in requires],
            }]}), encoding="utf-8")
        return path

    ddi("journal.cppm", ["onchain.journal"])
    ddi("backend.cppm", [partition], interface=False)
    ddi("journal.cpp", requires=["onchain.journal", partition])
    ddi("platform/posix.cpp", requires=["onchain.journal", partition])
    expected = {"onchain.journal": set()}
    if checker.scanner_graph(fixture, mapping, implementations, private) != expected:
        raise SystemExit("Private partition normalization failed")

    def reject(message):
        try:
            checker.scanner_graph(fixture, mapping, implementations, private)
        except ValueError as error:
            if message not in str(error):
                raise
        else:
            raise SystemExit("Accepted invalid private partition or platform graph")

    wrong = ddi("platform/windows.cpp", requires=["onchain.journal", partition])
    reject("Unexpected module owner")
    wrong.unlink()
    ddi("journal.cppm", ["onchain.journal"], [partition])
    reject("Forbidden private partition import")
    ddi("journal.cppm", ["onchain.journal"])
    ddi("backend.cppm", [partition], interface=True)
    reject("Unexpected private partition provider")
    ddi("backend.cppm", [partition], interface=False)
    ddi("journal.cpp", requires=["onchain.journal"])
    reject("Missing private partition import")
    ddi("journal.cpp", requires=["onchain.journal", partition])
    (base / "backend.cppm.o.ddi").unlink()
    reject("Missing private partition scan")
print("Private partition isolation and exclusive platform implementation verified.")

with tempfile.TemporaryDirectory() as directory:
    fixture = Path(directory)
    system_file = fixture / "CMakeFiles/4.5.1/CMakeSystem.cmake"
    system_file.parent.mkdir(parents=True)
    system_file.write_text('set(CMAKE_HOST_SYSTEM_NAME "Linux")\n'
                           'set(CMAKE_SYSTEM_NAME "Windows")\n', encoding="utf-8")
    if checker.configured_system(fixture) != "Windows":
        raise SystemExit("Platform selection must use the configured target, not the host")
    other = fixture / "CMakeFiles/4.6.0/CMakeSystem.cmake"
    other.parent.mkdir(parents=True)
    other.write_text('set(CMAKE_SYSTEM_NAME "Darwin")\n', encoding="utf-8")
    try:
        checker.configured_system(fixture)
    except ValueError:
        pass
    else:
        raise SystemExit("Ambiguous configured target system was accepted")
print("Configured target OS selection verified independently of the host.")

# Keep exact ownership across the three observed compiler output layouts.
for suffix, version in ((".o.ddi", 1), (".obj.ddi", 1), (".ddi", 0)):
    with tempfile.TemporaryDirectory() as directory:
        fixture = Path(directory)
        base = fixture / "CMakeFiles/journal.dir"
        base.mkdir(parents=True)
        partition = "onchain.journal:backend"
        private = {partition: {"target": "journal", "source": "backend.cppm",
                               "importers": ["journal.cpp", "posix.cpp"]}}
        implementations = {"journal": ["journal.cpp", "posix.cpp"]}
        mapping = {"journal": "onchain.journal"}

        def write_scan(source, provides=(), requires=(), interface=True, ending=suffix):
            path = base / (source + ending)
            path.write_text(json.dumps({
                "version": version, "revision": 0, "rules": [{
                    "provides": [{"logical-name": name, "is-interface": interface}
                                 for name in provides],
                    "requires": [{"logical-name": name} for name in requires],
                }]}), encoding="utf-8")
            return path

        write_scan("journal.cppm", ["onchain.journal"])
        write_scan("backend.cppm", [partition], interface=False)
        write_scan("journal.cpp", requires=["onchain.journal", partition])
        write_scan("posix.cpp", requires=["onchain.journal", partition])
        if checker.scanner_graph(fixture, mapping, implementations, private) != {
                "onchain.journal": set()}:
            raise SystemExit(f"Compiler scan normalization failed: {suffix}")

        if version == 0:
            # GCC's paired reports must agree for interfaces, private
            # partitions and ordinary implementation units alike.
            paired = [
                write_scan("journal.cppm", ["onchain.journal"], ending=".o.ddi"),
                write_scan("backend.cppm", [partition], interface=False, ending=".o.ddi"),
                write_scan("journal.cpp", requires=["onchain.journal", partition],
                           ending=".o.ddi"),
                write_scan("posix.cpp", requires=["onchain.journal", partition],
                           ending=".o.ddi"),
            ]
            if checker.scanner_graph(fixture, mapping, implementations, private) != {
                    "onchain.journal": set()}:
                raise SystemExit("Equivalent GCC scan pair rejected")
            write_scan("journal.cpp", requires=["onchain.journal", partition, "onchain.extra"],
                       ending=".o.ddi")
            try:
                checker.scanner_graph(fixture, mapping, implementations, private)
            except ValueError as error:
                if "Conflicting GCC scan reports" not in str(error):
                    raise
            else:
                raise SystemExit("Conflicting GCC scan pair accepted")
            for path in paired:
                path.unlink()

        duplicate_suffix = ".o.ddi" if suffix == ".obj.ddi" else ".obj.ddi"
        extra = write_scan("journal.cpp", requires=["onchain.journal", partition],
                           ending=duplicate_suffix)
        try:
            checker.scanner_graph(fixture, mapping, implementations, private)
        except ValueError as error:
            if "Duplicate implementation scan" not in str(error):
                raise
        else:
            raise SystemExit("Duplicate implementation scan accepted")
        extra.unlink()
        extra = write_scan("unknown.cpp", requires=["onchain.journal"])
        try:
            checker.scanner_graph(fixture, mapping, implementations, private)
        except ValueError as error:
            if "Unexpected module owner" not in str(error):
                raise
        else:
            raise SystemExit("Unknown implementation scan accepted")
print("Clang/GCC scan suffixes and strict implementation ownership verified.")
