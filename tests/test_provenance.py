"""Reject altered bundled sources and metadata without touching the real bundle."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import sync_sources


class ProvenanceTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="gyldan-docs-provenance-")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.source = self.root / "vendor/gyldan-shared-py/README.md"
        self.source.parent.mkdir(parents=True)
        self.data = b"# Trusted pinned owner documentation\n"
        self.source.write_bytes(self.data)
        self.commit = "a" * 40
        self.manifest = {
            "schema_version": 1,
            "revisions": {"gyldan-shared-py": self.commit},
            "sources": [{"repository": "gyldan-shared-py", "commit": self.commit,
                         "path": "README.md", "destination": "vendor/gyldan-shared-py/README.md",
                         "sha256": hashlib.sha256(self.data).hexdigest()}],
        }
        self.manifest_path = self.root / "source-manifest.json"
        self.patch = patch.multiple(sync_sources, ROOT=self.root, MANIFEST=self.manifest_path)
        self.patch.start()
        self.addCleanup(self.patch.stop)
        self.write_manifest()

    def write_manifest(self):
        self.manifest_path.write_text(json.dumps(self.manifest), encoding="utf-8")

    def test_valid_isolated_bundle_is_accepted(self):
        self.assertEqual(sync_sources.check()["revisions"], self.manifest["revisions"])

    def test_tampered_bundled_bytes_are_rejected(self):
        self.source.write_bytes(self.data + b"Unreviewed modification\n")
        with self.assertRaisesRegex(ValueError, "source snapshot changed"):
            sync_sources.check()

    def test_entry_commit_must_match_the_pinned_repository_revision(self):
        self.manifest["sources"][0]["commit"] = "b" * 40
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "does not match pinned revision"):
            sync_sources.check()

    def test_destination_cannot_relabel_a_source_as_another_repository(self):
        self.manifest["sources"][0]["destination"] = "vendor/gyldan-core/README.md"
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "destination does not match"):
            sync_sources.check()

    def test_source_requires_a_revision_for_its_repository(self):
        self.manifest["revisions"] = {"gyldan-core": self.commit}
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "no allowed pinned revision"):
            sync_sources.check()

    def test_unrecognized_repository_is_rejected(self):
        self.manifest["revisions"]["unreviewed-external"] = self.commit
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "outside the documentation allowlist"):
            sync_sources.check()


if __name__ == "__main__":
    unittest.main()
