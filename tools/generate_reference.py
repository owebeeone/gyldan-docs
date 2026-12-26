"""Generate API/CLI/source reference pages from the verified bundled sources.

Run without arguments to refresh, or --check to verify committed generated pages.
No native extension, installed Gyldan package or private-repository access needed.
"""
from __future__ import annotations

import argparse
import ast
from functools import partial
from pathlib import Path
import re
import sys
from urllib.parse import quote

from sync_sources import CPP_REPOSITORIES, ROOT, check


def cell(value) -> str:
    return str(value).replace("|", "\\|").replace("\n", " ")


class Reference:
    def __init__(self, manifest):
        self.manifest = manifest
        self.entries = {(e["repository"], e["path"]): e for e in manifest["sources"]}

    def entry(self, repository, path):
        return self.entries[repository, path]

    def bytes(self, repository, path):
        return (ROOT / self.entry(repository, path)["destination"]).read_bytes()

    def text(self, repository, path):
        return self.bytes(repository, path).decode("utf-8-sig")

    def url(self, repository, path):
        self.entry(repository, path)
        return f"https://github.com/owebeeone/{repository}/blob/main/{quote(path, safe='/')}"

    def link(self, repository, path, label=None):
        return f"[{label or path}]({self.url(repository, path)})"

    def banner(self, title, sources):
        lines = [f"# {title}", "", "This page is generated from committed owner sources bundled with this site.",
                 "The [source inventory](sources.md) lists the bundled repositories; later", "working-tree changes are outside this reference.", ""]
        lines += ["Source: " + "; ".join(self.link(repo, path, f"{repo}: {path}") for repo, path in sources) + ".", ""]
        return "\n".join(lines) + "\n"


def object_contract_reference(ref):
    result = "## YIDL-generated objects and Core Py contracts\n\n"
    result += """Application examples lead with YIDL-generated Python classes, typed object
properties, collections and queries through `gyldan.ObjectHandle`. Native Shared
sessions now supply the complete first-build Core Py provider through
`ObjectHandle(database.get_handle("main"))`. The separate reference backend remains
useful when a tutorial explicitly selects `gyldan_testing.MemoryStorage`.

The captured native provider baseline is qualified; [source and evidence
details](sources.md) distinguish its 2,024 passing cases and expected Windows
creation skips from later Windows directory changes. The lower-level
NativeHandle scripting conveniences remain available through CoreHandle for
existing scripts and the CLI.

"""
    for repo, path, names in (
        ("gyldan-python", "src/gyldan/objects.py", {"ObjectHandle"}),
        ("gyldan-core-py", "src/gyldan_core/interfaces.py", {"StorageIf", "Handle", "ConceptInstance"}),
    ):
        result += "Owner source: " + ref.link(repo, path) + ".\n\n"
        for node in ast.parse(ref.text(repo, path)).body:
            if not isinstance(node, ast.ClassDef) or node.name not in names:
                continue
            result += f"### `{node.name}`\n\n| Public member | Description |\n| --- | --- |\n"
            for method in node.body:
                if not isinstance(method, ast.FunctionDef) or method.name.startswith("_"):
                    continue
                signature = re.sub(r"^self,?\s*", "", ast.unparse(method.args))
                summary = (ast.get_docstring(method) or "See the owner contract for provider obligations and errors.").split("\n\n")[0]
                result += f"| `{cell(method.name + '(' + signature + ')')}` | {cell(summary)} |\n"
            result += "\n"
    return result


def python_reference(ref):
    sources = [("gyldan-shared-py", f"src/gyldan_shared/{name}")
               for name in ("provider.py", "core_provider.py", "model.py", "_logging.py")]
    result = ref.banner("Python API", [("gyldan-python", "src/gyldan/objects.py"),
                                          ("gyldan-core-py", "src/gyldan_core/interfaces.py"), *sources])
    result += """## Choose the interface

Use generated classes through `gyldan.ObjectHandle` for ordinary application
code. Core Py defines the provider contract; native Shared's `CoreHandle` now
implements it. Open a database session, then construct
`ObjectHandle(database.get_handle("main"))` for generated classes, queries,
transactions, folders and captured historical views.

For current alpha schema evolution, see the separate
[Python migration API](migrations.md) and
[migration tutorial](../tutorials/schema-migrations.md).

For current alpha graph selections, saved lenses and live updates, see
[Graph queries and watches](active-queries.md).

The bundled `gyldan_shared` source additionally exposes a lower-level scripting
subset using plain dictionaries and tagged values. Its signatures are recorded
later on this page so existing scripts and CLI behavior remain reproducible.
"""
    result += object_contract_reference(ref)
    result += """## Native Shared provider and session interfaces

`gyldan_shared.Catalog` opens real file-backed databases. In the bundled source,
`NativeDatabaseSession.get_handle()` returns `CoreHandle`, which implements the
Core Py handle protocol and retains NativeHandle's scripting conveniences.

## Catalog and session ownership

Use `Catalog(path).create(name)` once for a new database and
`Catalog(path).open(name=name)` for later sessions. Opening accepts a database
UUID, name or root-journal selector, with at most one selector supplied. Context
managers close sessions. Retaining a handle keeps its Python database wrapper
alive, but explicit session close invalidates model access.

Native blocking operations release the GIL. The plugin owns the native database
and logging lifetimes; it does not substitute a memory provider. Creation follows
Files capabilities: the captured provider baseline has expected Windows creation
skips. Strict fresh Windows creation requires local NTFS and refuses ReFS and
unqualified routes by default. Local ReFS can opt in to best-effort creation; see
[Windows ReFS](../operations/windows-refs.md) and
[platform capabilities](../operations/platforms.md).

"""
    method_notes = {
        "start_transaction": "Try the handle's writer lock once. Raises WriterBusy if another transaction holds it.",
        "get_handle": "Obtain CoreHandle, a Core Py provider, by root label (default `main`) or an existing child UUID; pass it to ObjectHandle for generated classes.",
        "version": "Complete ancestry coordinates: `(handle_uuid, change_number)` pairs.",
        "change": "Current receiver-local committed change; a live view can advance after another writer commits.",
        "at": "Read-only historical view, not a destructive restore.",
        "previous_change": "Previous transaction in this handle, or `None` at the beginning.",
        "versions": "Iterate receiver-local committed change numbers newest first.",
        "transaction": "Commit on normal body exit; attempt rollback on a body exception. Commit errors propagate.",
        "commit": "Return this attempt's acknowledged change and update `last_commit`.",
        "rollback": "Abandon the open transaction; does not delete earlier committed changes.",
        "concept_id": "Look up a concept by its visible name.",
        "create_record": "Create an instance with scalar initial values in an open transaction; return its UUID.",
        "define_concept": "Create schema and attach definitions in an open transaction; return the concept UUID.",
        "record": "Read one record as `id`, `concept`, scalar `properties` and `keyed` entries.",
        "records": "Read a committed fixed snapshot, including inherited instances. Pagination currently scans identities.",
        "set": "Assign a scalar value or a keyed entry in an open transaction.",
        "remove": "Remove a scalar/keyed value, not an entire instance.",
        "install_folders": "One-time schema installation in an open transaction; conflicting names are refused.",
        "add_to_folder": "Set a reference keyed by the entry UUID. Engine validates target inheritance.",
        "remove_from_folder": "Remove membership; the referenced record remains.",
    }
    for repository, path in sources:
        tree = ast.parse(ref.text(repository, path))
        for node in tree.body:
            if isinstance(node, ast.ClassDef) and node.name == "TreeLayout":
                fields = [
                    f"{ast.unparse(field.target)}={ast.unparse(field.value)}"
                    for field in node.body
                    if isinstance(field, ast.AnnAssign) and field.value is not None
                ]
                result += f"## `TreeLayout(*, {', '.join(fields)})`\n\n"
                result += """An immutable set of named node sizes for a fresh journal rebuild.
The B+ size counts keys, and the radix size counts slots. Values are integers
of at least two, subject to storage limits. Pass one layout as
`default_tree_layout` and use `replay_tree_layouts` for per-handle overrides.
See [rebuild with another layout](../operations/recovery-and-backups.md#rebuild-with-another-layout).

"""
            elif isinstance(node, ast.ClassDef) and node.name in {"Catalog", "NativeDatabaseSession", "NativeHandle", "CoreHandle", "NativeInstance", "NativeBuilder", "NativeQueryCursor"}:
                result += f"## `{node.name}`\n\n"
                if node.name == "NativeHandle":
                    result += "These lower-level scripting conveniences are inherited by CoreHandle. Applications normally use generated objects through ObjectHandle. Do not construct a native capsule yourself. `last_commit` starts as `None` and records this wrapper's last successful commit acknowledgment.\n\n"
                if node.name == "CoreHandle":
                    result += "The native implementation of the Core Py Handle interface. `database.get_handle(name=\"main\")` returns this object. It additionally inherits the scripting helpers listed under NativeHandle.\n\n"
                result += "| Member | Contract |\n| --- | --- |\n"
                for member in node.body:
                    if not isinstance(member, (ast.FunctionDef, ast.AsyncFunctionDef)):
                        continue
                    if member.name.startswith("_") and not (member.name == "__init__" and node.name == "Catalog") and not (member.name == "__iter__" and node.name == "NativeQueryCursor"):
                        continue
                    signature = ast.unparse(member.args)
                    signature = re.sub(r"^self,?\s*", "", signature)
                    prop = any(isinstance(d, ast.Name) and d.id == "property" for d in member.decorator_list)
                    display = member.name if prop else f"{member.name}({signature})"
                    contract = method_notes.get(member.name) or (ast.get_docstring(member) or "Delegates to the native session/provider; native errors propagate.").split("\n\n")[0]
                    if node.name == "NativeInstance" and member.name == "get_handle":
                        contract = "Return this instance's owning CoreHandle/view."
                    result += f"| `{cell(display)}` | {cell(contract)} |\n"
                result += "\n"
            elif isinstance(node, ast.FunctionDef) and not node.name.startswith("_"):
                if path.endswith("provider.py") and node.name not in {"create_database", "open_database"}:
                    continue
                result += f"### `{node.name}({ast.unparse(node.args)})`\n\n"
                result += (ast.get_docstring(node) or "Forward to the selected database's native logging control.") + "\n\n"
    result += """## Values, definitions and results

See [values and errors](values-errors.md) for JSON/Python transport. A record is
a plain dictionary: `id`, `concept`, `properties`, `keyed`. A keyed property maps
to an array of `{"key": ..., "value": ...}` entries so key kinds remain visible.
Schema shorthand such as `{"title": "string"}` creates an optional property;
use metadata such as `{"property_type": "string", "required": True}` when needed.
`target_concept` names a visible concept. Native validation remains authoritative.

`last_commit` is preferable when recording this wrapper's own successful change
for later reads. `change` describes the current live view and may advance.

## Logging

The public module-level logging functions accept a database/session, not a
filesystem path alone. Categories currently include `files`, `mapped`, `journal`
and `shared`. Explicit `log_level` overrides `GYLDAN_ENABLE_LOGS` at open/create.
Disable drains and joins; session close is terminal and idempotent. Diagnostic
logs are separate from logical replay journals and do not request durability
barriers. Keep the database open while using its model handles.
"""
    return result


def cli_reference(ref):
    repository, path = "gyldan-shared-py", "src/gyldan_shared/cli.py"
    tree = ast.parse(ref.text(repository, path))
    builders = {"parser", "_nonnegative", "_decode_limit_argument", "_add_decode_limit_arguments",
                "_pending_limit_argument", "_add_pending_limit_arguments", "_seconds"}
    functions = [node for node in tree.body if isinstance(node, ast.FunctionDef)
                 and node.name in builders]
    if {node.name for node in functions} != builders:
        raise ValueError("CLI parser shape changed; update the reference generator")
    # Execute only the parser-building definitions from verified source.
    # Application imports/functions and native operations never execute here.
    # Argument types are not called while building help text, so the
    # provider's limit validators are replaced by stand-ins.
    def unavailable(*_arguments):
        raise RuntimeError("argument validation is not available while generating reference pages")
    environment = {"argparse": argparse, "Path": Path, "partial": partial,
                   "_validate_decode_limit": unavailable, "_validate_pending_limit": unavailable,
                   "__doc__": ast.get_docstring(tree)}
    exec(compile(ast.Module(body=functions, type_ignores=[]), path, "exec"), environment)
    parser = environment["parser"]()
    sub = next(action for action in parser._actions if isinstance(action, argparse._SubParsersAction))
    result = ref.banner("CLI reference", [(repository, path)])
    result += """The wheel installs `gyldan-shared`; `python -m gyldan_shared` is equivalent.
Global options precede the command. These signatures/options are generated
directly from the bundled argparse construction, with no native extension load.

```text
gyldan-shared [GLOBAL OPTIONS] COMMAND [COMMAND OPTIONS]
```

"""
    def actions_table(actions):
        text = "| Argument or option | Default / requirement | Meaning |\n| --- | --- | --- |\n"
        for action in actions:
            if isinstance(action, argparse._SubParsersAction):
                continue
            name = ", ".join(action.option_strings) if action.option_strings else action.dest.upper()
            required = "required" if action.required else "optional"
            default = required if not action.option_strings else ("—" if action.default == argparse.SUPPRESS else "unset" if action.default is None else repr(action.default))
            if action.required:
                default = "required"
            help_text = (action.help or "").removesuffix(" (default: %(default)s)")
            if action.choices:
                help_text += " Choices: " + ", ".join(map(str, action.choices)) + "."
            if isinstance(action, argparse._AppendAction):
                help_text += " Repeat this option for each value."
            text += f"| `{cell(name)}` | {cell(default)} | {cell(help_text)} |\n"
        return text + "\n"
    result += "## Global options\n\n" + actions_table(parser._actions)
    result += "## Commands\n\n"
    help_by_command = {action.dest: action.help for action in sub._choices_actions}
    for name, command in sub.choices.items():
        result += f"### `{name}`\n\n" + help_by_command.get(name, "") + ".\n\n" + actions_table(command._actions)
        for group in command._mutually_exclusive_groups:
            names = [" / ".join(action.option_strings) for action in group._group_actions]
            result += ("Exactly one" if group.required else "At most one") + " of " + ", ".join(f"`{name}`" for name in names) + ".\n\n"
    result += """## Results, exit status and history

Successful output is JSON on stdout. Usage errors exit 2; ordinary operation/input
failures exit 1 with diagnostics on stderr; success and help exit 0. Modifying
model commands return `id` and the operation's acknowledged `change`. For property
removal, membership changes and folder schema installation, `id` is null.

Reads open a read-only session. Each modifying model command opens one transaction.
Historical `--at NUMBER` and `--at previous` open read-only views; they never
restore or rewrite current data. Numbers are local to the selected handle.
`previous` means the previous transaction in that handle, not the last change to
the requested record. A no-op need not advance the change number.

Lists return records with `id`, `concept`, `properties` and `keyed`; `info` returns
the database identity and ancestry version pairs. `databases` returns the catalog
inventory with problems preserved. Reference values use `{"$ref": "UUID"}` and
bigints use `{"$bigint": "decimal text"}`. File inputs are UTF-8 JSON objects.
Duplicate fields and nonstandard NaN/Infinity values in schema/data input are
refused. `--limit` bounds output; current pagination still scans identities.

Creation preserves native capability refusals. Strict fresh Windows creation
requires local NTFS and refuses ReFS and unqualified routes by default;
`--allow-best-effort-directory-creation` opts in to best-effort creation on local
ReFS (see [Windows ReFS](../operations/windows-refs.md)). The
captured provider baseline records expected Windows creation skips. See
[platform capabilities](../operations/platforms.md). No force flag substitutes an in-memory database.
Complete instance deletion, bulk imports, general query expressions, child/merge
commands and destructive restore are not exposed by this CLI.
"""
    return result


CPP_PURPOSES = {
    "gyldan-base": "Semantic numbers, bytes, UUIDs, errors and checksums.",
    "gyldan-cowar": "Standalone directory archiver with per-unit writer coordination for recognized Gyldan files.",
    "gyldan-bigint": "Exact arbitrary-size integer values and interchange.",
    "gyldan-key-encoding": "Ordered tuple bytes, field-aware comparison and range bounds.",
    "gyldan-query": "Shared condition vocabulary, evaluation, planning and traversal.",
    "gyldan-store": "Store contracts, stored references, leases and bindings.",
    "gyldan-radix-map": "Persistent copy-on-write map over numeric IDs.",
    "gyldan-object-table": "Stable object IDs and transaction-relative object resolution.",
    "gyldan-bplus-tree": "Persistent ordered tree, interning and configurable bindings.",
    "gyldan-grow-list": "Persistent append-oriented lists and histories.",
    "gyldan-generations": "Segment pointers, deterministic allocation and immutable snapshots.",
    "gyldan-files": "File/mapping/locking/synchronization contracts and compiled OS adapters.",
    "gyldan-catalog": "Common file headers, inventory, naming and publication.",
    "gyldan-journal": "Native journal framing, writers, readers and recovery.",
    "gyldan-mapped": "Mapped segment provider, transaction heads, seals and replacement.",
    "gyldan-core": "Model values, handles, provider interfaces and generated logical records.",
    "gyldan-engine": "One model implementation over supplied storage and services.",
    "gyldan-memory": "Heap assembly and logical capture/replay of that Engine.",
    "gyldan-shared": "Native file-backed assembly, journal authority, recovery and logging.",
    "gyldan-log": "Structured diagnostics with owned deferred capture and lazy contexts.",
    "gyldan-testing": "Reusable worlds, error assertions and allocation helpers.",
}


def cpp_reference(ref):
    result = ref.banner("C++ packages and public interfaces", [("gyldan-core", "include/gyldan/core/handle.h"),
                                                               ("gyldan-shared", "include/gyldan/shared/storage.h")])
    result += """Gyldan's C++ packages target C++23 and use CMake exported targets. Most
algorithm packages are header-only. Files owns compiled native adapters; Core
owns a compiled generated Taut foundation. The complete native system therefore
has compiled parts even though its public facades are largely templates.

## Consume installed packages

```cmake
cmake_minimum_required(VERSION 3.25)
project(my_gyldan_app LANGUAGES CXX)
find_package(gyldan-memory CONFIG REQUIRED)
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE gyldan::memory)
```

Use `gyldan-shared` / `gyldan::shared` for the native assembly. A source workspace
can supply sibling packages through `GYLDAN_DEPENDENCY_ROOT`; installed consumers
use `CMAKE_PREFIX_PATH`. Test support is separate from production dependencies.
Follow the selected package's build and provider requirements.

## File region locks

`gyldan::files::LockOptions` selects a shared or exclusive hold on one byte
of a named lock file. The API uses the same options on Windows and POSIX.
The default constructor takes byte zero exclusively. This example holds
byte one shared and opens an existing file with read access.

```cpp
namespace f = gyldan::files;
namespace b = gyldan::base;

f::DiskLock::name_type key(folder, name);
f::DiskLock reader(key, f::LockOptions{
    .hold = f::LockHold::shared,
    .offset = b::ByteOffset::at(1),
    .access = f::FileAccess::read_only,
});
```

Acquisition returns immediately and throws `files::LockBusy` on contention.
Disjoint byte offsets are independent. Shared manages byte zero for
writable opens and byte one for format recovery. See
[recovery and backups](../operations/recovery-and-backups.md#normal-reopening).

## Runtime tree layouts

The native engine reads the layout from the working-copy root. A B+ binding
with `bplus_tree::RuntimeCapacity` takes `bplus_tree::NodeOptions{.node_size = 33}`
when constructing its reader or writer. For a runtime radix map, pass
`radix_map::NodeOptions{.node_size = 5}` to `RuntimeRadixMap::empty` or when
loading its stored root. The sizes remain fixed for the lifetime of that
working copy.

## Package index

| Package | Exported public alias(es) | Responsibility |
| --- | --- | --- |
"""
    for repo in CPP_REPOSITORIES:
        cmake = ref.text(repo, "CMakeLists.txt")
        aliases = re.findall(r"add_library\((gyldan::[a-zA-Z0-9_]+)\s+ALIAS", cmake, re.I)
        result += f"| [{repo}](#{repo}) | {', '.join(f'`{alias}`' for alias in aliases)} | {CPP_PURPOSES[repo]} |\n"
    for repo in CPP_REPOSITORIES:
        result += f"\n## {repo}\n\n{CPP_PURPOSES[repo]}\n\n"
        if (repo, "dev-docs/API.md") in ref.entries:
            result += "Owner's interface contract: " + ref.link(repo, "dev-docs/API.md") + ".\n\n"
        elif (repo, "README.md") in ref.entries:
            result += "Owner's package guide: " + ref.link(repo, "README.md") + ".\n\n"
        headers = sorted(path for owner, path in ref.entries if owner == repo and path.startswith("include/") and path.endswith(".h"))
        for path in headers:
            result += "- " + ref.link(repo, path, path.removeprefix("include/")) + "\n"
    result += """
## Core model lifetime and ownership

`core::Storage` obtains handles from a provider. Copies of `core::Handle` retain
provider state; a fixed handle pins a view, while a live handle follows its
provider's current view. `Version` contains ordered `(handle, change)` ancestry
coordinates. A change number alone is receiver-local and is not a database-wide
timestamp. Explicit session close and process/fork policy remain provider guards.

Reads and writes use that selected view. Transactions build private state and
publish a coherent root; earlier fixed views remain immutable. Refer to Core's
provider contract for exact operations, and Engine/Memory/Shared validation for
the concrete backend. Generic structure conformance is not physical durability
qualification. See [values and errors](values-errors.md).
"""
    return result


def values_reference(ref):
    sources = [("gyldan-core-py", "src/gyldan_core/values.py"),
               ("gyldan-core-py", "src/gyldan_core/errors.py"),
               ("gyldan-core", "include/gyldan/core/value.h"),
               ("gyldan-core", "include/gyldan/core/errors.h")]
    result = ref.banner("Values, keys, schema and errors", sources)
    result += """## Generated objects and typed Core values

Application code uses generated object attributes and collections through
`ObjectHandle`. The native Core Py adapter transports `PropertyValue`,
`PropertyType`, `QueryKey`, query conditions and captured schema descriptors.
References are generated objects at the application layer and typed identities
at the provider boundary. Unrestricted typed bigint values and integer keys use
sign/magnitude transport, preserving values beyond CPython's decimal-digit guard
without changing that process-wide guard.

## Lower-level scripting and CLI transport

| Kind | Native Python/CLI representation | Notes |
| --- | --- | --- |
| Text | Python string / JSON string | UTF-8 text, including embedded NULs; not a length-sorted byte string. |
| Number, integer | Python int / JSON integer within signed 64-bit range | Boolean is a distinct kind. |
| Number, real | Python float / JSON decimal | Floating identity and numeric query equality are separate concerns. |
| Big integer | `{"$bigint": "decimal text"}` | Exact arbitrary-size signed integer. |
| Boolean | `True`/`False`, JSON `true`/`false` | Not an integer property value. |
| Explicit null | `None`, JSON `null` | Distinct from absence and a targetless reference. |
| Reference | `{"$ref": "UUID"}` | Engine validates the visible target and required concept inheritance. |
| Targetless reference | `{"$ref": None}` / `{"$ref": null}` | A reference value with no target. |

These are the legacy NativeHandle/CLI transport forms, retained as conveniences
on CoreHandle. Decimal JSON bigint tags still obey Python's decimal conversion
guard; that limitation does not apply to the qualified typed Core bigint path.

## Property definitions

Properties have a name, type and required flag. Metadata can describe a default,
shape, target concept, element/value types and Python name. Concept inheritance
contributes inherited definitions. A required Person reference accepts Person or
a derived concept such as Manager, while a Book is incompatible. The Engine
performs schema/reference validation; a helper does not bypass it.

Concepts and property definitions are ordinary model instances with published
builtin UUIDs. Their metadata is data, so changes participate in normal
transactions and history. Incompatibility never triggers an implicit
conversion: existing instances change only through an explicit
[Python migration](migrations.md).

## Keys and ordering

A scalar uses the no-key selector (`None`). Keyed values can use boolean,
integer, real and text keys. Key kinds remain distinct even when Python equality
would collapse them. Core Py's `QueryKey` preserves kind identity when building
a mapping containing, for example, both integer `1` and real `1.0`.

Integer ordered-key encoding canonicalizes equal integer values across supported
integer widths. Text uses escaped termination so embedded zero bytes and lexical
prefixes remain ordered. Full encoded-key comparison is tuple-lexicographic;
it does not implement an AND of independent inequalities. Field-aware comparison
reports the part that ended a match. Index seek/zigzag algorithms belong to
query/storage traversal, not key generation.

## Core Py error vocabulary

| Exception | Meaning / caller action |
| --- | --- |
| `NotThere` | Requested model entity/value/change is absent; inspect its named reason. |
| `NotAcceptable` | Invalid value/schema/name/type; correct the request. |
| `NotAllowed` | Operation violates state/view/lifecycle rules. |
| `WriterBusy` | Another writer holds the relevant unit authority; do not assume a transaction began. |
| `DatabaseRefused` | Catalog/open selection or native database admission was refused. |
| `StagingIOError` | Proven staging I/O noncommit, with cause and attempt identity; follow the failed-attempt acknowledgment/recovery contract. |
| `CommitOutcomeUnknown` | Commit outcome is uncertain; determine the outcome before retrying the logical operation. |

The native provider maps named model failures into this Core Py vocabulary and
preserves journal causes and attempt/outcome evidence. Boundary misuse and
native I/O can additionally raise Python `ValueError`, `TypeError`, `OSError`
or `RuntimeError`. Native Files `OSError` carries operation/category/capability
evidence. Preserve that evidence when reporting failures. Translation coverage
does not itself establish genuine native append-failure injection or physical
power-cut qualification.

## Failure boundaries

For a proven noncommitted staging failure, live reads return the transaction's
starting view. An explicit failed attempt remains open/read-only until its end
acknowledgment; a later transaction can recover and begin in the same session.
Immutable captured views retain their own snapshots. This differs from uncertain
commit I/O, where retrying a logical operation without outcome resolution can
duplicate effects. Lifecycle/BEGIN failures must not leave a phantom transaction.

The CLI rolls back when a command body fails and propagates commit failures.
It reports failure, not successful publication, for exceptions. Neither a generic
`OSError` nor matching error text proves a noncommit. Physical power-loss recovery
and native capability qualification are provider concerns; Memory's logical
capture/replay tests do not establish those guarantees.
"""
    return result


def source_reference(ref):
    manifest = ref.manifest
    result = """# Source revisions and evidence

The site bundles selected committed owner documentation and API source under
`vendor/`. `source-manifest.json` records the provenance of every bundled file.
Those selected inputs make documentation builds independent of access to other
private repositories. They are reference inputs, not a complete buildable source
distribution. Authoritative source links may require GitHub repository access.

Updates are explicit: `python tools/sync_sources.py --workspace ..`, followed by
`python tools/generate_reference.py`. Verification uses `--check` on each tool
and needs only this repository. It does not fetch or import native code. Review
the changed revisions, generated contracts and examples together.

| Repository | Bundled files |
| --- | ---: |
"""
    for repository in manifest["revisions"]:
        count = sum(entry["repository"] == repository for entry in manifest["sources"])
        result += f"| [{repository}](https://github.com/owebeeone/{repository}) | {count} |\n"
    result += "\n## Owner validation records\n\n"
    for (repository, path), entry in sorted(ref.entries.items()):
        if path.startswith("dev-docs/") and ("VALIDATION" in path.upper() or path.endswith("TESTING_CHECKPOINT.md")):
            result += "- " + ref.link(repository, path, f"{repository}: {Path(path).name}") + "\n"
    result += """
## Qualification scope

An API snapshot is not a claim that every working-tree edit has passed every
test. Each owner record identifies its tested source and limits. Engine/Memory's
working checkpoint reports 1,360 cases in 24 configurations; Shared's archived E
checkpoint reports 1,104 cases, and its provider archives report 5,918. Those
figures do not automatically qualify later logging or Python model-bridge work.

## Native Core Py and generated-object baseline

The owner-reported final provider baseline passed **2,024 cases, with 16 expected
Windows fresh-creation skips and zero failures/errors**, across 15 profile aliases
and 30 Debug/Release configurations. The aliases cover **11 distinct**
OS/compiler/filesystem combinations; paired Windows aliases ran separately.
The package includes Core Py model/query/layer conformance, generated objects
and folders, cached readings, snapshots, selected history, reopen and CLI checks.

The frozen non-Pi and final Pi source captures (870 files each) have byte-identical runtime/test source; differences
are CMake timeout configurability and README/validation documentation. Owner
comparison confirms the 12 `native/` and `src/` files in the bundled Shared Py
source match the qualified baseline. The later Windows durable-directory fix
is outside these captures and needs separate qualification. Windows fresh
creation remains an expected skip in that baseline.

Mac/Pi workers inherited an 8,192-descriptor budget. Pi CTest used a 7,200-second
test timeout; these are validation-worker settings, not library changes to an
application's process limits. Explicit-close lifetime cases bound resource
counts by the initial count plus eight rather than claiming literal zero delta.
Windows 10 ran CPython 3.14.0rc3, explicitly a prerelease. Rosetta x86 Mac
execution is not native Intel-hardware evidence. Controlled faults and error
translation do not certify every physical power cut or a genuine UnitFiles
append-failure injection.

The bundled committed validation document predates the final completion
addendum. The totals above record the owner's 18 November 2026 completion
report. Uncommitted handoff and Windows creation notes were not silently copied
into the source bundle. A future explicit source refresh can include them once
their owner commits them.

## Repository map

The map below is the committed workspace map bundled from `gyldan-wz`. It describes architecture/status as surveyed then; the validation
records above define the exact qualification boundaries.

![Gyldan repository map](repo-map.svg)
"""
    return result


def outputs(ref):
    index = """# Reference

Application examples use YIDL-generated classes through `gyldan.ObjectHandle`.
Native Shared sessions supply the first-build Core Py provider through
`ObjectHandle(database.get_handle("main"))`; the captured provider baseline is
qualified. The separate reference provider remains useful when selected
explicitly. Check the source/evidence record for exact platform and
qualification boundaries, particularly the separately changing Windows creation path.

Lower-level NativeHandle scripting conveniences and CLI contracts remain
documented for reproducible scripts, alongside the generated-object interface.

- [Python API](python.md): generated ObjectHandle/Core Py contracts first, then native scripting and logging.
- [Python migration API](migrations.md): alpha proposals, reports, converters and transaction rules.
- [Graph queries and watches](active-queries.md): lenses, tracked evaluation, active UI queries and resume.
- [CLI reference](cli.md): generated command signatures, options and defaults.
- [C++ packages](cpp.md): exported targets, public headers and provider boundaries.
- [Values, keys, schema and errors](values-errors.md): kinds, transport and failure semantics.
- [Bytes values and queries](../tutorials/bytes-queries.md): declarations, comparison and substring behavior in the bytes-capable alpha.
- [Source revisions and evidence](sources.md): bundled inputs, owner validation and repository map.

Signatures and CLI options are generated from bundled committed sources;
source links go to each owner repository's `main` branch. The site does not fetch private sibling
repositories or load a native extension to generate its reference.
"""
    return {
        "docs/reference/index.md": index.encode(),
        "docs/reference/python.md": python_reference(ref).encode(),
        "docs/reference/cli.md": cli_reference(ref).encode(),
        "docs/reference/cpp.md": cpp_reference(ref).encode(),
        "docs/reference/values-errors.md": values_reference(ref).encode(),
        "docs/reference/sources.md": source_reference(ref).encode(),
        "docs/reference/repo-map.svg": ref.bytes("gyldan-wz", "dev-docs/repo-map.svg"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="fail if generated outputs differ")
    args = parser.parse_args()
    try:
        ref = Reference(check())
        changed = []
        for name, data in outputs(ref).items():
            path = ROOT / name
            if args.check:
                if not path.exists() or path.read_bytes() != data:
                    changed.append(name)
            else:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
        if changed:
            raise ValueError("stale generated reference: " + ", ".join(changed))
        print("Reference pages " + ("verified." if args.check else "generated."))
        return 0
    except (OSError, ValueError, StopIteration, SyntaxError) as error:
        print(f"reference: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
