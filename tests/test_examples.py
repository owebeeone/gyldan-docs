"""Dependency-free syntax checks; executing examples is a separate native gate."""
import ast
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]


class DocumentationExamplesTest(unittest.TestCase):
    def test_authored_python_fences_parse(self):
        count = 0
        pages = [path
                 for directory in ("getting-started", "tutorials", "concepts", "recipes",
                                   "operations")
                 for path in sorted((ROOT / "docs" / directory).glob("*.md"))]
        # The migration reference is authored; the other reference pages are generated.
        pages.append(ROOT / "docs" / "reference" / "migrations.md")
        for path in pages:
            if path.exists():
                    text = path.read_text(encoding="utf-8")
                    for number, code in enumerate(re.findall(r"```python\n(.*?)\n```", text, re.S), 1):
                        with self.subTest(page=str(path.relative_to(ROOT)), block=number):
                            ast.parse(code, filename=f"{path}:python-block-{number}")
                        count += 1
        self.assertGreater(count, 0, "No authored Python documentation examples found")

    def test_runnable_pages_have_python_examples(self):
        # tools/run_examples.py executes these pages block by block.
        for page in ("operations/read-index.md", "reference/migrations.md",
                     "tutorials/bytes-queries.md", "tutorials/schema-migrations.md"):
            text = (ROOT / "docs" / page).read_text(encoding="utf-8")
            with self.subTest(page=page):
                self.assertTrue(re.search(r"```python\n", text), "page lost its examples")

    def test_downloadable_example_scripts_parse(self):
        for name in ("library.py", "object_layer.py", "native_library.py", "read_index.py",
                     "schema_migrations.py"):
            path = ROOT / "examples" / name
            with self.subTest(script=name):
                ast.parse(path.read_text(encoding="utf-8"), filename=str(path))


if __name__ == "__main__":
    unittest.main()
