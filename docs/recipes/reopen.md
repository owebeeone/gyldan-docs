# Reopen and select a database

Bind the catalog to the same native directory used for creation. Inventory first
when you do not know which databases it contains:

```python
from gyldan_shared import Catalog

catalog = Catalog("./data")
for info in catalog.databases():
    print(info.name, info.database_id, info.root_journal, info.problems)
```

Inventory carries identity and diagnostic information; it is not an instruction
to repair or delete reported files manually.

## Select by name or UUID

```python
with catalog.open(name="library", read_only=True) as database:
    database_id = database.database_id()
    print(database.database_id())

with catalog.open(database_id=database_id, read_only=True) as database:
    print(database.database_id())
```

Choose one selector per open. A name is convenient for a human-facing workflow;
the UUID is the persisted logical identity. The root-journal filename is another
supported selector, using `root_journal=...`. Passing several selectors is
refused before native opening.

When a catalog contains exactly one selectable database, `catalog.open()` can
select it implicitly. With several databases, use an explicit name or UUID.

## CLI equivalent

```sh
gyldan-shared --catalog ./data databases
gyldan-shared --catalog ./data --database library info
gyldan-shared --catalog ./data --database library list Book
```

Each command creates a separate session. The CLI selects by database name;
the Python API additionally exposes UUID and root-journal selection.

## Generated objects and a native adapter

Catalog selection and native session lifetime are separate from generated
application objects. Use ObjectHandle over a qualified Core Py provider adapter;
do not pass the smaller native scripting handle to it and expect missing
interfaces to appear. The [main Library tutorial](../tutorials/library.md) selects
its reference backend explicitly, while the [native example](../tutorials/native-library.md)
proves file-backed reopening through the verified scripting surface.

## Do not reuse closed handles

```python
with catalog.open(name="library") as first:
    old_handle = first.get_handle()

with catalog.open(name="library") as second:
    handle = second.get_handle()  # obtain a new handle for this session
    print(handle.version)
```

The old wrapper remains associated with the closed first session. Reopening
does not retarget it. Historical views have the same session-lifetime boundary.
