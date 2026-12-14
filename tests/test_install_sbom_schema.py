"""Opt-in integration checks using the explicitly provisioned official schema."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / "scripts/check_install_sbom_schema.py"
BOM = None
SCHEMAS = None


class SchemaTests(unittest.TestCase):
    def setUp(self):
        if BOM is None or SCHEMAS is None:
            self.skipTest("Explicit BOM and pinned schema directory required; run this file directly")
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.bom = self.root / "bom.json"
        self.document = json.loads(BOM.read_text(encoding="utf-8"))

    def run_tool(self, directory=None):
        self.bom.write_text(json.dumps(self.document), encoding="utf-8")
        return subprocess.run([sys.executable, str(SCRIPT), str(self.bom),
                               str(directory or SCHEMAS)], capture_output=True,
                              text=True, timeout=15)

    def test_actual_bom(self):
        result = self.run_tool()
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_schema_rejects_bad_component_type(self):
        self.document["metadata"]["component"]["components"][0]["type"] = "not-a-cyclonedx-type"
        self.assertEqual(self.run_tool().returncode, 1)

    def test_schema_rejects_invalid_hash(self):
        for item in self.document["metadata"]["component"]["components"]:
            if item["type"] == "file":
                item["hashes"][0]["content"] = "not-a-digest"
                break
        else:
            self.fail("Expected a file component")
        self.assertEqual(self.run_tool().returncode, 1)

    def test_incomplete_composition_required(self):
        self.document["compositions"][0]["aggregate"] = "complete"
        self.assertEqual(self.run_tool().returncode, 1)

    def test_modified_schema_rejected(self):
        copied = self.root / "schema"
        copied.mkdir()
        for name in ("bom-1.6.schema.json", "spdx.schema.json", "jsf-0.82.schema.json"):
            shutil.copyfile(SCHEMAS / name, copied / name)
        with (copied / "spdx.schema.json").open("ab") as stream:
            stream.write(b"\n")
        self.assertEqual(self.run_tool(copied).returncode, 1)

    def test_missing_schema_rejected(self):
        self.assertEqual(self.run_tool(self.root).returncode, 1)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: test_install_sbom_schema.py BOM SCHEMA_DIRECTORY")
    BOM = Path(sys.argv[1]).resolve(strict=True)
    SCHEMAS = Path(sys.argv[2]).resolve(strict=True)
    unittest.main(argv=[sys.argv[0], "-v"])
