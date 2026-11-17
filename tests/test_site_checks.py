"""Regression cases for failures that a valid documentation deployment must catch."""
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1] / "tools"
spec = importlib.util.spec_from_file_location("check_site", TOOLS / "check_site.py")
checker = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checker)


class SiteChecks(unittest.TestCase):
    def fixture(self, root):
        (root / "search").mkdir()
        (root / "search/search_index.json").write_text(json.dumps({"docs": [{"text": "Gyldan"}]}), encoding="utf-8")
        (root / "guide").mkdir()
        (root / "guide/index.html").write_text('<h1 id="usage">Usage</h1>', encoding="utf-8")

    def test_directory_links_and_fragments(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.fixture(root)
            (root / "index.html").write_text('<a href="guide/#usage">Use it</a><a href="https://example.com/private">Source</a>', encoding="utf-8")
            self.assertEqual(checker.check(root), (2, 1))

    def test_stale_links_fail(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.fixture(root)
            (root / "index.html").write_text('<a href="missing/">Bad</a>', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "missing local link"):
                checker.check(root)

    def test_stale_anchors_fail(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.fixture(root)
            (root / "index.html").write_text('<a href="guide/#absent">Bad</a>', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "missing anchor"):
                checker.check(root)

    def test_empty_search_is_not_a_usable_site(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.fixture(root)
            (root / "index.html").write_text("<h1>Home</h1>", encoding="utf-8")
            (root / "search/search_index.json").write_text('{"docs": []}', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "search index"):
                checker.check(root)
