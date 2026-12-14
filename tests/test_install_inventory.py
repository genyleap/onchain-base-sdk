"""Deterministic, isolated install-inventory contract tests."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / "scripts/install_inventory.py"


class InventoryTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.prefix = self.root / "prefix"
        self.prefix.mkdir()
        self.archive = self.prefix / "libonchain_core.a"
        self.archive.write_bytes(b"fixture archive")
        self.exports = self.prefix / "OnchainBaseSdkTargets.cmake"
        self.exports.write_text(
            'add_library(OnchainBaseSdk::Core STATIC IMPORTED)\n'
            'add_library(OnchainBaseSdk::Test STATIC IMPORTED)\n'
            '  INTERFACE_LINK_LIBRARIES "OnchainBaseSdk::Core;'
            '\\$<LINK_ONLY:Boost::json>"\n', encoding="utf-8")
        self.manifest = self.root / "install_manifest.txt"
        self.write_manifest([self.exports, self.archive])
        self.inventory = self.root / "inventory.json"

    def write_manifest(self, entries):
        self.manifest.write_text("\n".join(map(str, entries)) + "\n", encoding="utf-8")

    def run_tool(self, mode="--output", path=None):
        return subprocess.run([sys.executable, str(SCRIPT), str(self.prefix),
                               str(self.manifest), mode, str(path or self.inventory)],
                              capture_output=True, text=True, timeout=15)

    def assert_rejected(self, mode="--output"):
        result = self.run_tool(mode)
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)

    def test_inventory_and_relocation_independent_order(self):
        result = self.run_tool()
        self.assertEqual(result.returncode, 0, result.stderr)
        value = json.loads(self.inventory.read_text())
        self.assertEqual(value["fileCount"], 2)
        self.assertEqual(value["externalLinkRequirements"], ["Boost::json"])
        self.assertEqual(len(value["exportedTargets"]), 2)
        self.assertFalse(value["completeSbom"])
        self.assertFalse(value["provenanceVerified"])
        self.assertNotIn(str(self.prefix), self.inventory.read_text())
        self.assertEqual(value["files"][1]["sha256"],
                         hashlib.sha256(self.archive.read_bytes()).hexdigest())
        self.write_manifest([self.archive, self.exports])
        self.assertEqual(self.run_tool("--check").returncode, 0)
        relocated = self.root / "relocated"
        self.prefix.rename(relocated)
        self.prefix = relocated
        self.write_manifest([relocated / self.archive.name, relocated / self.exports.name])
        self.assertEqual(self.run_tool("--check").returncode, 0)

    def test_changed_bytes(self):
        self.assertEqual(self.run_tool().returncode, 0)
        self.archive.write_bytes(b"changed archive")
        self.assert_rejected("--check")

    def test_missing_file(self):
        self.archive.unlink()
        self.assert_rejected()

    def test_unexpected_file(self):
        (self.prefix / "extra.a").write_bytes(b"extra")
        self.assert_rejected()

    def test_duplicate_manifest(self):
        self.write_manifest([self.archive, self.exports, self.archive])
        self.assert_rejected()

    def test_outside_path(self):
        self.write_manifest([self.archive, self.exports, self.root / "other"])
        self.assert_rejected()

    def test_traversal_manifest(self):
        self.write_manifest([self.archive, self.prefix / ".." / self.prefix.name / self.exports.name])
        self.assert_rejected()

    def test_symlink_file(self):
        self.archive.unlink()
        self.archive.symlink_to(self.exports)
        self.assert_rejected()

    def test_symlink_directory(self):
        (self.prefix / "linked").symlink_to(self.root, target_is_directory=True)
        self.assert_rejected()

    def test_missing_internal_dependency(self):
        self.exports.write_text(self.exports.read_text().replace(
            "OnchainBaseSdk::Core;", "OnchainBaseSdk::Missing;"))
        self.assert_rejected()

    def test_unsupported_link_expression(self):
        self.exports.write_text(self.exports.read_text().replace(
            "LINK_ONLY", "UNSUPPORTED"))
        self.assert_rejected()

    def test_unsupported_export_target(self):
        self.exports.write_text(self.exports.read_text().replace(
            "Test STATIC IMPORTED", "Test SHARED IMPORTED"))
        self.assert_rejected()

    def test_no_overwrite(self):
        self.inventory.write_bytes(b"retained")
        self.assert_rejected()
        self.assertEqual(self.inventory.read_bytes(), b"retained")

    def test_no_output_inside_prefix(self):
        result = self.run_tool(path=self.prefix / "inventory.json")
        self.assertEqual(result.returncode, 1)
        self.assertFalse((self.prefix / "inventory.json").exists())


if __name__ == "__main__":
    unittest.main()
