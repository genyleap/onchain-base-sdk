"""Check the local, explicitly incomplete BOM projection contract."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class BomTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        root = Path(self.temp.name)
        self.prefix = root / "prefix"
        self.prefix.mkdir()
        self.version = self.prefix / "OnchainBaseSdkConfigVersion.cmake"
        self.version.write_text('set(PACKAGE_VERSION "0.1.0")\n')
        self.exports = self.prefix / "OnchainBaseSdkTargets.cmake"
        self.exports.write_text('add_library(OnchainBaseSdk::Core STATIC IMPORTED)\n'
                                '  INTERFACE_LINK_LIBRARIES "\\$<LINK_ONLY:Boost::json>;Threads::Threads"\n')
        self.manifest = root / "manifest"
        self.manifest.write_text(str(self.version) + "\n" + str(self.exports) + "\n")
        self.inventory = root / "inventory.json"
        self.labels = root / "labels.json"
        self.bom = root / "bom.json"
        self.observed = {"Boost::json": {"version": "1.83.0", "observation": "Fixture package label"},
                         "Threads::Threads": {"version": None, "observation": "No version label"}}
        self.write_labels()
        self.assertEqual(subprocess.run([sys.executable, str(ROOT / "scripts/install_inventory.py"),
                                        str(self.prefix), str(self.manifest), "--output",
                                        str(self.inventory)], capture_output=True, timeout=15).returncode, 0)

    def write_labels(self):
        self.labels.write_text(json.dumps(self.observed))

    def run_tool(self, mode="--output", path=None):
        return subprocess.run([sys.executable, str(ROOT / "scripts/install_sbom.py"),
                               str(self.prefix), str(self.manifest), str(self.inventory),
                               str(self.labels), mode, str(path or self.bom)],
                              capture_output=True, text=True, timeout=15)

    def rejected(self):
        result = self.run_tool()
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertFalse(self.bom.exists())

    def test_bom_contract(self):
        result = self.run_tool()
        self.assertEqual(result.returncode, 0, result.stderr)
        value = json.loads(self.bom.read_text())
        self.assertEqual(value["bomFormat"], "CycloneDX")
        self.assertEqual(value["specVersion"], "1.6")
        self.assertEqual(value["compositions"][0]["aggregate"], "incomplete")
        root = value["metadata"]["component"]
        self.assertEqual(root["version"], "0.1.0")
        files = [item for item in root["components"] if item["type"] == "file"]
        self.assertEqual(len(files), 2)
        for item in files:
            self.assertEqual(item["hashes"][0]["content"],
                             hashlib.sha256((self.prefix / item["name"]).read_bytes()).hexdigest())
        external = {item["name"]: item for item in value["components"]}
        self.assertEqual(external["Boost::json"]["version"], "1.83.0")
        self.assertNotIn("version", external["Threads::Threads"])
        self.assertEqual(len(value["dependencies"]), 1)
        self.assertEqual(set(value["dependencies"][0]["dependsOn"]),
                         {item["bom-ref"] for item in external.values()})
        refs = [item["bom-ref"] for item in root["components"] + value["components"]] + [root["bom-ref"]]
        self.assertEqual(len(refs), len(set(refs)))
        self.assertNotIn(str(self.prefix), self.bom.read_text())
        self.assertEqual(self.run_tool("--check").returncode, 0)

    def test_missing_label(self):
        del self.observed["Threads::Threads"]
        self.write_labels()
        self.rejected()

    def test_extra_label(self):
        self.observed["unrelated"] = self.observed["Boost::json"]
        self.write_labels()
        self.rejected()

    def test_invalid_version(self):
        self.observed["Boost::json"]["version"] = 183
        self.write_labels()
        self.rejected()

    def test_duplicate_label(self):
        self.labels.write_text('{"Boost::json":{},"Boost::json":{}}')
        self.rejected()

    def test_changed_installed_bytes(self):
        self.exports.write_text(self.exports.read_text() + "# changed\n")
        self.rejected()

    def test_no_overwrite(self):
        self.bom.write_bytes(b"retained")
        self.assertEqual(self.run_tool().returncode, 1)
        self.assertEqual(self.bom.read_bytes(), b"retained")

    def test_no_output_inside_prefix(self):
        self.assertEqual(self.run_tool(path=self.prefix / "bom.json").returncode, 1)

    def test_changed_retained_bom(self):
        self.assertEqual(self.run_tool().returncode, 0)
        self.bom.write_bytes(b"changed")
        self.assertEqual(self.run_tool("--check").returncode, 1)


if __name__ == "__main__":
    unittest.main()
