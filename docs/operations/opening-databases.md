# Create, select and reopen databases

A `Catalog` is bound to a filesystem directory. It inventories databases there
and returns sessions for one selected database. A Gyldan Folder is a model
record and has no role in filesystem selection.

The examples on this page inspect administrative/session state. Application
record examples use the YIDL-generated object model through Shared Py's native
Core Py adapter; the low-level scripting conveniences remain useful for inspection.

```python
from gyldan import ObjectHandle
from gyldan_shared import Catalog

catalog = Catalog("./data")
for info in catalog.databases():
    print(info.name, info.database_id, info.root_journal, info.problems)

with catalog.open(name="library", read_only=True) as database:
    print(database.database_id())
    objects = ObjectHandle(database.get_handle("main"))
    print(objects.get_version())
```

## Choose one selector

| Selector | Python spelling |
| --- | --- |
| Only unambiguous database in the catalog | `catalog.open()` |
| Portable database name | `catalog.open(name="library")` |
| Logical database UUID | `catalog.open(database_id=identity)` |
| Exact root-journal filename from inventory | `catalog.open(root_journal=filename)` |

Pass at most one selector. The CLI's `--database` selects by name. Inventory
diagnostics remain meaningful even when a selection subsequently refuses to
open; keep the reported identities and filenames when investigating.

Native discovery does not choose a database by the lexically greatest filename,
most recent timestamp or largest UUID. Duplicate identity claims, ambiguous
lineage and unsupported metadata can prevent a writable open.

## Create a new database

On a supported creation platform:

```python
with catalog.create("library") as database:
    objects = ObjectHandle(database.get_handle("main"))
    print(database.database_id(), objects.get_version())
```

`create` refuses a collision; `open` reuses existing storage. The portable name
is 1–64 lowercase ASCII characters, starts and ends with a letter or digit,
and can contain underscores and hyphens internally. Reserved names such as
`con`, `nul`, `com1` and `lpt1` are refused. Names such as `library` and
`project_2026` are suitable. Filesystem paths can have a different, Unicode-rich
spelling; they are not database names.

The captured provider baseline refused Windows durable recursive-directory
creation. A newer Files change has separate local fresh-creation acceptance on
local NTFS; its expanded GCI qualification is ongoing. Strict creation refuses
ReFS and unqualified Windows routes by default; local ReFS can opt in to
best-effort creation ([Windows ReFS](windows-refs.md)). Check your build's capability record; making a
directory by hand does not establish the required guarantee. See
[platform capabilities](platforms.md).

## Configure tree node sizes

Native creation accepts named sizes for each handle's B+ and radix trees.
The defaults are 14 keys per B+ node and 32 slots per radix node. A B+ branch
can have one more child than its key capacity. Use integer sizes of at least
2, within the allocator and segment limits. Odd sizes are supported.

```python
from gyldan_core import HandleEnum

with catalog.create("library_tuned", bplus_node_size=33, radix_node_size=5) as database:
    root = database.get_handle("main")
    child = root.create_handle(HandleEnum.COW, bplus_node_size=3, radix_node_size=732)
    print(child.get_id())
```

The root header for each handle records its own layout. Later opens use that
layout for its numbered segments. To specify sizes for a fresh journal
rebuild, use [the replay layout options](recovery-and-backups.md#rebuild-with-another-layout).

## Own sessions explicitly

Use context managers or `close()`. Close is terminal and idempotent; reopen by
asking the catalog for a new session. Do not reuse model handles from a closed
session, or carry an open native session into a forked process. Open a new
session in the process that will use it.

Native handles and generated/query/history facades may retain wrapper objects.
Explicit session close revokes their native payloads and releases storage
resources without waiting for garbage collection. Later access through retained
facades refuses the closed session. A retained logging control can still expose
drained statistics without keeping model storage alive.

Long live histories can pin many mapped contexts and descriptors. The baseline
Mac/Pi workers inherited an 8,192-descriptor budget; the library does not alter
application limits automatically. See [resource capabilities](platforms.md).

Read-only mode is a capability boundary. It does not grant permission to create
missing schema or repair an unready database by writing. Opening a historical
view also provides no permission to modify it.

Multiple writable sessions can be open together. The writer lock is per
handle, and each handle admits one write transaction at a time. A read-only
session holds a shared format region for its lifetime. An incompatible-format
rebuild needs that region exclusively and returns `DatabaseRefused("busy")`
while a reader holds it.

For open refusals, continue with [errors](errors.md) and
[recovery and backups](recovery-and-backups.md).
