# Reopen and select a database

Bind the catalog to the same native directory used for creation. Inventory first
when you do not know which databases it contains:

```python
from gyldan import ObjectHandle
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
    objects = ObjectHandle(database.get_handle("main"))
    print(objects.get_version())

with catalog.open(database_id=database_id, read_only=True) as database:
    objects = ObjectHandle(database.get_handle("main"))
    print(objects.get_version())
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

Catalog selection and session lifetime belong to Shared. The session's Core Py
handle connects directly to generated application objects:

```python
with catalog.open(name="library", read_only=True) as database:
    objects = ObjectHandle(database.get_handle("main"))
    Book = objects.get_class("Book")
    from gyldan import query
    print([book.title for book in query(Book)])
```

This assumes Book is already defined. Use the persisted UUID with
`objects.get(record_uuid)` when retrieving a particular record. The
[main Library tutorial](../tutorials/library.md) shows a complete create/write/close/
reopen sequence through native generated objects.

## Do not reuse closed handles

```python
with catalog.open(name="library") as first:
    old_objects = ObjectHandle(first.get_handle("main"))

with catalog.open(name="library") as second:
    objects = ObjectHandle(second.get_handle("main"))
    print(objects.get_version())
```

The old wrapper remains associated with the closed first session. Reopening
does not retarget it. Historical views have the same session-lifetime boundary.
