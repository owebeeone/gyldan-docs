"""Bundle committed documentation/API inputs; verify without private checkouts.

Update explicitly with: python tools/sync_sources.py --workspace ..
Verify only with:       python tools/sync_sources.py --check
"""
from __future__ import annotations

import argparse
from collections import Counter
from contextlib import contextmanager
import hashlib
import json
from pathlib import Path, PurePosixPath
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "source-manifest.json"
CPP_REPOSITORIES = (
    "gyldan-base", "gyldan-bigint", "gyldan-key-encoding", "gyldan-query",
    "gyldan-store", "gyldan-radix-map", "gyldan-object-table", "gyldan-bplus-tree",
    "gyldan-grow-list", "gyldan-generations", "gyldan-files", "gyldan-catalog",
    "gyldan-journal", "gyldan-mapped", "gyldan-core", "gyldan-engine",
    "gyldan-memory", "gyldan-shared", "gyldan-log", "gyldan-testing", "gyldan-cowar",
)
REPOSITORIES = CPP_REPOSITORIES + (
    "gyldan-shared-py", "gyldan-core-py", "gyldan-python", "gyldan-test-py",
    "gyldan-gci", "gyldan-wz",
)
HEADER_NAMES = {
    "gyldan-base": {"bytes.h", "uuid.h", "error.h", "number.h", "tree_layout.h"},
    "gyldan-cowar": {"archive.h", "gyldan_lock.h"},
    "gyldan-bigint": {"bigint.h", "errors.h"},
    "gyldan-key-encoding": {"key_encoding.h", "compare.h", "bounds.h", "types.h"},
    "gyldan-query": {"query.h", "condition.h", "query_planner.h", "executor.h"},
    "gyldan-store": {"store.h", "concepts.h", "reference.h"},
    "gyldan-radix-map": {"radix_map.h", "runtime_radix_map.h", "types.h"},
    "gyldan-object-table": {"table_store.h", "reference.h", "identity.h"},
    "gyldan-bplus-tree": {"bplus_tree.h", "binding.h", "intern_pool.h", "types.h"},
    "gyldan-grow-list": {"grow_list.h", "grow_history.h", "radix_slots.h"},
    "gyldan-generations": {"generations.h", "store.h", "checkpoint.h", "segment_pointer.h", "segment_space.h"},
    "gyldan-files": {"files.h", "basic_file.h", "basic_folder.h", "types.h"},
    "gyldan-catalog": {"catalog.h", "header.h", "inventory.h", "types.h"},
    "gyldan-journal": {"journal.h", "reader.h", "writer.h", "types.h", "checkpoint.h"},
    "gyldan-mapped": {"mapped.h", "root_codec.h", "segment_header.h", "types.h",
                      "physical_recovery.h", "checkpoint_origin.h"},
    "gyldan-core": {"core.h", "handle.h", "storage.h", "value.h", "key.h", "definition.h", "identities.h", "errors.h", "types.h"},
    "gyldan-engine": {"database.h", "storage.h", "journal.h", "replay.h"},
    "gyldan-memory": {"memory.h", "services.h"},
    "gyldan-shared": {"shared.h", "authority.h", "database.h", "storage.h", "types.h", "logging.h"},
    "gyldan-log": {"gyldan_log.h", "runtime.h", "context.h", "record_builder.h"},
    "gyldan-testing": {"worlds.h", "allocation.h", "reason.h"},
}


def git(repository: Path, *arguments: str) -> bytes:
    return subprocess.check_output(["git", "-C", str(repository), *arguments])


def wanted(repository: str, name: str) -> bool:
    path = PurePosixPath(name)
    if any(part in {"scratch", "build", ".git", "__pycache__"} for part in path.parts):
        return False
    if repository == "gyldan-wz":
        return name in {"dev-docs/repo-map.dot", "dev-docs/repo-map.svg",
                        "dev-docs/CPP_ENVIRONMENTS_AND_REPO_LAYOUT_STANDARD.md",
                        "dev-docs/CPP_CODING_STANDARDS.md"}
    if name in {"README.md", "CMakeLists.txt", "pyproject.toml"}:
        return True
    if name.startswith("dev-docs/") and path.suffix == ".md":
        return path.name in {"API.md", "DESIGN.md", "REQUIREMENTS.md", "VALIDATION.md",
                             "Validation.md", "PROVIDER_API.md", "PROVIDER_CAPABILITIES.md",
                             "FOUNDATION_API.md", "RECORD_ENCODING.md", "QUERY_BINDING_API.md",
                             "TESTING_CHECKPOINT.md", "ENGINE_MEMORY_DECISIONS.md",
                             "IMPLEMENTATION.md", "IMPLEMENTATION_STATUS.md",
                             "STAGING_ROLLBACK_VALIDATION.md", "CATALOG_AND_HISTORY_API.md",
                             "CORE_PY_PROVIDER_HANDOFF.md", "WINDOWS_CREATION_VALIDATION.md"}
    if repository in CPP_REPOSITORIES and name.startswith("include/"):
        excluded = {"generated", "conformance", "detail"} | ({"testing"} if repository != "gyldan-testing" else set())
        return path.name in HEADER_NAMES[repository] and not (excluded & set(path.parts))
    if repository == "gyldan-shared-py":
        return (name.startswith("src/gyldan_shared/") and path.suffix == ".py"
                or name.startswith("docs/") and path.suffix in {".md", ".py"}
                or name in {"native/model_bridge.h", "native/core_bridge.h", "native/module.cpp"})
    if repository == "gyldan-core-py":
        return name.startswith("src/gyldan_core/") and path.suffix == ".py" and "conformance" not in path.parts
    if repository == "gyldan-python":
        return name.startswith("src/gyldan/") and path.suffix == ".py" and len(path.parts) == 3
    return False


def destination(name: str, root: Path) -> Path:
    path = (root / name).resolve()
    if not path.is_relative_to((root / "vendor").resolve()):
        raise ValueError(f"bundle destination escapes vendor/: {name}")
    return path


def check(root: Path | None = None, manifest_path: Path | None = None) -> dict:
    if manifest_path is None:
        manifest_path = MANIFEST if root is None else root / MANIFEST.name
    root = ROOT if root is None else root
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if manifest.get("schema_version") != 1:
        raise ValueError("unsupported source manifest")
    revisions = manifest.get("revisions")
    if not isinstance(revisions, dict) or not revisions:
        raise ValueError("source revisions must be a nonempty repository mapping")
    if set(revisions) - set(REPOSITORIES):
        raise ValueError("source revision contains a repository outside the documentation allowlist")
    for repository, commit in revisions.items():
        if not isinstance(commit, str) or len(commit) != 40 or any(c not in "0123456789abcdef" for c in commit):
            raise ValueError(f"invalid source revision: {repository}")
    seen = set()
    for entry in manifest["sources"]:
        repository = entry["repository"]
        source = entry["path"]
        if repository not in REPOSITORIES or repository not in revisions:
            raise ValueError(f"source repository has no allowed pinned revision: {repository}")
        if entry["commit"] != revisions[repository]:
            raise ValueError(f"source commit does not match pinned revision: {repository}/{source}")
        logical_path = PurePosixPath(source)
        if logical_path.is_absolute() or ".." in logical_path.parts or logical_path.as_posix() != source:
            raise ValueError(f"invalid source path: {source}")
        name = entry["destination"]
        if name != f"vendor/{repository}/{source}":
            raise ValueError(f"source destination does not match repository/path: {name}")
        if name in seen:
            raise ValueError(f"duplicate destination: {name}")
        seen.add(name)
        data = destination(name, root).read_bytes()
        if hashlib.sha256(data).hexdigest() != entry["sha256"]:
            raise ValueError(f"source snapshot changed: {name}; refresh explicitly or restore its pinned bytes")
        if not wanted(repository, source):
            raise ValueError(f"source is outside the documentation allowlist: {name}")
    actual = {file.relative_to(root).as_posix() for file in (root / "vendor").rglob("*") if file.is_file()}
    if actual != seen:
        raise ValueError(f"unmanifested or missing source files: {sorted(actual ^ seen)}")
    return manifest


def stage_refresh(workspace: Path, staging: Path) -> None:
    (staging / "vendor").mkdir()
    entries = []
    revisions = {}
    for name in REPOSITORIES:
        repository = workspace if name == "gyldan-wz" else workspace / name
        commit = git(repository, "rev-parse", "HEAD").decode().strip()
        revisions[name] = commit
        tree = git(repository, "ls-tree", "-r", "--name-only", commit).decode().splitlines()
        for source in sorted(path for path in tree if wanted(name, path)):
            data = git(repository, "show", f"{commit}:{source}")
            target = f"vendor/{name}/{source}"
            file = destination(target, staging)
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_bytes(data)
            entries.append({"repository": name, "commit": commit, "path": source,
                            "destination": target, "sha256": hashlib.sha256(data).hexdigest()})
    manifest = {
        "schema_version": 1,
        "description": "Selected committed documentation and API reference inputs, not a complete build-source capsule.",
        "update_command": "python tools/sync_sources.py --workspace ..",
        "revisions": revisions,
        "sources": entries,
    }
    (staging / MANIFEST.name).write_text(
        json.dumps(manifest, indent=2) + "\n", encoding="utf-8"
    )


@contextmanager
def refresh_lock(build: Path):
    with (build / "source-refresh.lock").open("a+b") as lock:
        lock.seek(0)
        try:
            if sys.platform == "win32":
                import msvcrt

                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl

                fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as error:
            raise ValueError("unable to acquire the source refresh lock") from error
        yield


def recover_refresh(refresh: Path, vendor: Path) -> None:
    if not (refresh / ".source-refresh").is_file():
        raise ValueError("unrecognized pending source refresh")
    # Publication commits when the new manifest leaves the staged directory.
    # Keep rollback idempotent in case recovery itself is interrupted.
    if (refresh / MANIFEST.name).exists():
        updated = refresh / "vendor"
        backup = refresh / "previous-vendor"
        if not updated.exists():
            # A retry must not discard edits made to the live tree after interruption.
            check(ROOT, refresh / MANIFEST.name)
            vendor.rename(updated)
        if backup.exists():
            backup.rename(vendor)
    with tempfile.TemporaryDirectory(prefix="retired-refresh-", dir=refresh.parent) as retired:
        refresh.rename(Path(retired) / refresh.name)


def sync(workspace: Path) -> dict:
    vendor = ROOT / "vendor"
    # Stage the complete refresh on the same filesystem before changing any
    # live paths. Retain the previous bundle until the manifest is installed.
    build = ROOT / "build"
    build.mkdir(exist_ok=True)
    build = build.resolve()
    if not build.is_relative_to(ROOT.resolve()):
        raise ValueError("source refresh staging must stay in the documentation checkout")
    refresh = build / "pending-source-refresh"
    with refresh_lock(build):
        if refresh.resolve().parent != build or refresh.is_symlink():
            raise ValueError("source refresh staging is a symlink")
        if refresh.exists():
            recover_refresh(refresh, vendor)
        if MANIFEST.exists():
            check()  # Never silently overwrite locally changed bundled source.
        elif vendor.exists() and any(vendor.iterdir()):
            raise ValueError("refusing to replace vendor files without a source manifest")

        with tempfile.TemporaryDirectory(prefix="source-refresh-", dir=build) as temporary:
            staged = Path(temporary) / "next"
            staged.mkdir()
            stage_refresh(workspace, staged)
            manifest = check(staged)
            (staged / ".source-refresh").touch()
            staged.rename(refresh)
        try:
            if vendor.exists():
                vendor.rename(refresh / "previous-vendor")
            (refresh / "vendor").rename(vendor)
            (refresh / MANIFEST.name).replace(MANIFEST)
        finally:
            recover_refresh(refresh, vendor)
        return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--workspace", type=Path, help="read committed HEAD inputs from this workspace")
    mode.add_argument("--check", action="store_true", help="verify the bundled inputs without Git or network access")
    args = parser.parse_args()
    try:
        manifest = check() if args.check else sync(args.workspace.resolve())
        counts = Counter(entry["repository"] for entry in manifest["sources"])
        print(f"Verified {sum(counts.values())} source files from {len(counts)} pinned repositories.")
        return 0
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"source snapshots: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
