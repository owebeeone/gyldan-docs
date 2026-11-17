"""Dependency-free syntax checks; executing examples is a separate native gate."""
import ast
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]


class DocumentationExamplesTest(unittest.TestCase):
    def test_authored_python_fences_parse(self):
        count = 0
        for directory in ("getting-started", "tutorials", "concepts", "recipes"):
            for path in sorted((ROOT / "docs" / directory).glob("*.md")):
                text = path.read_text(encoding="utf-8")
                for number, code in enumerate(re.findall(r"```python\n(.*?)\n```", text, re.S), 1):
                    with self.subTest(page=str(path.relative_to(ROOT)), block=number):
                        ast.parse(code, filename=f"{path}:python-block-{number}")
                    count += 1
        self.assertGreater(count, 0, "No authored Python documentation examples found")

    def test_downloadable_example_scripts_parse(self):
        for name in ("library.py", "object_layer.py", "native_library.py"):
            path = ROOT / "examples" / name
            with self.subTest(script=name):
                ast.parse(path.read_text(encoding="utf-8"), filename=str(path))


if __name__ == "__main__":
    unittest.main()
