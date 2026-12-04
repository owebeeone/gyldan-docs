"""Execute the documentation's examples against the installed Gyldan packages.

This is the native gate that the dependency-free tests leave out. It needs
gyldan-python, gyldan-core-py, gyldan-test-py and a gyldan-shared-py build
importable by the interpreter that runs it:

    python tools/run_examples.py

Every example script runs in a fresh temporary directory, and every page
listed below has its Python blocks executed in order in one namespace, also in
a fresh directory. Nothing is written inside the repository.
"""
from __future__ import annotations

import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]

# Each script with the arguments that make it create what it needs. "{fresh}"
# is replaced by a directory that does not exist yet.
SCRIPTS = (
    ("library.py", ("--backend", "reference")),
    ("library.py", ("--backend", "shared", "--path", "{fresh}", "--database", "library")),
    ("object_layer.py", ()),
    ("native_library.py", ("{fresh}",)),
    ("read_index.py", ("{fresh}",)),
    ("schema_migrations.py", ("--backend", "reference")),
    ("schema_migrations.py", ("--backend", "shared", "--path", "{fresh}")),
)

# Pages whose Python blocks form one runnable sequence.
PAGES = (
    "docs/operations/read-index.md",
    "docs/reference/migrations.md",
    "docs/tutorials/bytes-queries.md",
    "docs/tutorials/schema-migrations.md",
)

BLOCK_RUNNER = """
import re, sys
from pathlib import Path
page = Path(sys.argv[1])
blocks = re.findall(r"```python\\n(.*?)\\n```", page.read_text(encoding="utf-8"), re.S)
if not blocks:
    raise SystemExit(f"{page} has no Python blocks")
namespace = {"__name__": "__documentation__"}
for number, code in enumerate(blocks, 1):
    try:
        exec(compile(code, f"{page.name}:python-block-{number}", "exec"), namespace)
    except BaseException:
        print(f"{page.name}: Python block {number} failed", file=sys.stderr)
        raise
"""


def run(label: str, arguments: list[str], directory: Path) -> bool:
    result = subprocess.run([sys.executable, *arguments], cwd=directory, text=True,
                            capture_output=True, env=os.environ.copy())
    print(("ok    " if result.returncode == 0 else "FAILED") + " " + label)
    if result.returncode != 0:
        sys.stdout.write(result.stdout[-2000:])
        sys.stdout.write(result.stderr[-4000:])
    return result.returncode == 0


def main() -> int:
    failures = 0
    for name, arguments in SCRIPTS:
        with tempfile.TemporaryDirectory(prefix="gyldan-docs-") as work:
            fresh = str(Path(work) / "catalog")
            resolved = [fresh if argument == "{fresh}" else argument for argument in arguments]
            label = "examples/" + " ".join([name, *arguments])
            failures += not run(label, [str(ROOT / "examples" / name), *resolved], Path(work))
    for page in PAGES:
        with tempfile.TemporaryDirectory(prefix="gyldan-docs-") as work:
            failures += not run(page, ["-c", BLOCK_RUNNER, str(ROOT / page)], Path(work))
    print(f"{len(SCRIPTS) + len(PAGES)} examples run, {failures} failed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
