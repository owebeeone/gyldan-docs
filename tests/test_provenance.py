"""Reject altered bundled sources and metadata without touching the real bundle."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
import subprocess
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

    def test_late_source_read_failure_preserves_the_old_bundle_for_retry(self):
        repositories = ("gyldan-shared-py", "gyldan-core-py")
        fail = True

        def git(repository, command, *args):
            if command == "rev-parse":
                return b"b" * 40
            if command == "ls-tree":
                return b"README.md\n"
            if fail and repository.name == repositories[-1]:
                raise subprocess.CalledProcessError(1, ["git", command, *args])
            return f"# Updated {repository.name}\n".encode()

        with patch.multiple(sync_sources, git=git, REPOSITORIES=repositories):
            with self.assertRaises(subprocess.CalledProcessError):
                sync_sources.sync(self.root)
            self.assertEqual(self.source.read_bytes(), self.data)
            self.assertEqual(sync_sources.check(), self.manifest)
            fail = False
            updated = sync_sources.sync(self.root)
            self.assertEqual(set(updated["revisions"]), set(repositories))
            self.assertEqual(len(updated["sources"]), 2)
            self.assertEqual(self.source.read_bytes(), b"# Updated gyldan-shared-py\n")

    def test_failed_manifest_publication_restores_the_previous_vendor_tree(self):
        def git(repository, command, *args):
            return {
                "rev-parse": b"b" * 40,
                "ls-tree": b"README.md\n",
                "show": b"# New source\n",
            }[command]

        with patch.multiple(sync_sources, git=git, REPOSITORIES=("gyldan-shared-py",)):
            with patch.object(Path, "replace", side_effect=OSError("manifest publication failed")):
                with self.assertRaisesRegex(OSError, "manifest publication failed"):
                    sync_sources.sync(self.root)
            self.assertEqual(self.source.read_bytes(), self.data)
            self.assertEqual(sync_sources.check(), self.manifest)

    def test_retry_recovers_after_a_process_exits_during_publication(self):
        pending = self.root / "build/pending-source-refresh"
        replacement = pending / "vendor/gyldan-shared-py/README.md"
        replacement.parent.mkdir(parents=True)
        data = b"# Unpublished source\n"
        replacement.write_bytes(data)
        (pending / ".source-refresh").touch()
        candidate = {
            **self.manifest,
            "sources": [{**self.manifest["sources"][0],
                         "sha256": hashlib.sha256(data).hexdigest()}],
        }
        (pending / self.manifest_path.name).write_text(json.dumps(candidate), encoding="utf-8")
        vendor = self.root / "vendor"
        vendor.rename(pending / "previous-vendor")
        (pending / "vendor").rename(vendor)
        self.assertNotEqual(self.source.read_bytes(), self.data)

        failure = subprocess.CalledProcessError(1, ["git", "rev-parse"])
        with patch.object(sync_sources, "git", side_effect=failure):
            with self.assertRaises(subprocess.CalledProcessError):
                sync_sources.sync(self.root)
        self.assertEqual(self.source.read_bytes(), self.data)
        self.assertEqual(sync_sources.check(), self.manifest)
        self.assertFalse(pending.exists())


if __name__ == "__main__":
    unittest.main()
