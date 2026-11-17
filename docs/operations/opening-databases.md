# Create, select and reopen databases

A `Catalog` is bound to a filesystem directory. It inventories databases there
and returns sessions for one selected database. A Gyldan Folder is a model
record and has no role in filesystem selection.

The examples on this page inspect administrative/session state. Application
record examples primarily use the YIDL-generated object model through a
compatible provider; the low-level native scripting handle remains useful for
inspection while Shared Py's full object-provider adapter is integrated.

```python
from gyldan_shared import Catalog

catalog = Catalog("./data")
for info in catalog.databases():
    print(info.name, info.database_id, info.root_journal, info.problems)

with catalog.open(name="library", read_only=True) as database:
    print(database.database_id())
    print(database.get_handle().version)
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
    handle = database.get_handle("main")
    print(database.database_id(), handle.version)
```

`create` refuses a collision; `open` reuses existing storage. The portable name
is 1–64 lowercase ASCII characters, starts and ends with a letter or digit,
and can contain underscores and hyphens internally. Reserved names such as
`con`, `nul`, `com1` and `lpt1` are refused. Names such as `library` and
`project_2026` are suitable. Filesystem paths can have a different, Unicode-rich
spelling; they are not database names.

Windows currently refuses the required durable recursive-directory creation.
An existing directory made with `mkdir` does not remove that capability limit.
See [platform capabilities](platforms.md).

## Own sessions explicitly

Use context managers or `close()`. Close is terminal and idempotent; reopen by
asking the catalog for a new session. Do not reuse model handles from a closed
session, or carry an open native session into a forked process. Open a new
session in the process that will use it.

A scripting model handle retains its database wrapper. Explicit close still
invalidates model access. A retained logging control can expose drained
statistics without keeping the database's model storage alive.

Read-only mode is a capability boundary. It does not grant permission to create
missing schema or repair an unready database by writing. Opening a historical
view also provides no permission to modify it.

For open refusals, continue with [errors](errors.md) and
[recovery and backups](recovery-and-backups.md).
