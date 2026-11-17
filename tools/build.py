"""Check source provenance, generated references and examples; build the site."""
from pathlib import Path
import subprocess
import sys
import shutil

ROOT = Path(__file__).resolve().parents[1]


def run(*arguments):
    subprocess.run([sys.executable, *map(str, arguments)], cwd=ROOT, check=True)


def main():
    run("tools/sync_sources.py", "--check")
    run("tools/generate_reference.py", "--check")
    run("-m", "unittest", "discover", "-s", "tests", "-v")
    downloads = ROOT / "docs/downloads"
    downloads.mkdir(parents=True, exist_ok=True)
    for example in (ROOT / "examples").glob("*.py"):
        shutil.copyfile(example, downloads / example.name)
    run("-m", "mkdocs", "build", "--strict", "--clean")
    run("tools/check_site.py")


if __name__ == "__main__":
    main()
