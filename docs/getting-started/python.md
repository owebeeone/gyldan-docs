# Python quickstart: generated objects

The primary Python application interface is `gyldan.ObjectHandle`. YIDL templates
generate classes from committed concept metadata, giving records ordinary
attributes and query expressions. The examples here select the in-memory
reference provider explicitly so the backend is never ambiguous.

Install the object layer and reference provider from available wheels or the
workspace sources described in [installation](installation.md).

## Define a concept and create records

```python
from gyldan import ObjectHandle, instance_id, query
from gyldan_testing import MemoryStorage

storage = MemoryStorage()
handle = ObjectHandle(storage.get_handle("main"))

with handle.transaction():
    book = handle.create("concept", name="Book")
    book.properties["title"] = handle.create(
        "property", name="title", property_type="string", required=True
    )
    book.properties["pages"] = handle.create(
        "property", name="pages", property_type="number", required=False
    )

with handle.transaction() as created:
    dune = handle.create("Book", title="Dune", pages=412)
created_change = created.change_number

Book = handle.get_class("Book")
assert isinstance(dune, Book)
print(instance_id(dune), dune.title, dune.pages)
```

Concept and property metadata are generated objects too. Commit the schema
before creating instances of its generated class. Use `handle.create("Book", ...)`
to create a database record; direct Python construction of Book is not the
record-creation operation.

## Query and update

```python
books = query(Book)
assert instance_id(books.where(books.title == "Dune").first()) == instance_id(dune)

with handle.transaction() as updated:
    dune.pages = 500
print(updated.change_number, dune.pages)
```

Assignments require a transaction. A normal exit commits; a body exception
cancels pending edits. Schema, reference and value validation remain the
provider's responsibility, with object-layer checks at its public boundary.

## Read an earlier generated object

```python
old = handle.at(created_change)
old_dune = old.get(instance_id(dune))
assert old_dune.pages == 412
assert dune.pages == 500
storage.close()
```

The historical handle is read-only and retains its own version/schema. It does
not restore old values over the current database.

## Connect persistent storage deliberately

The Shared Python package supplies native catalog/session management and a
verified scripting surface. Its complete generated-object provider connection
is being integrated. The reference example above is not a native persistent
connection and is never an automatic fallback for one.

Use the [Library tutorial](../tutorials/library.md) for a backend-independent
model workflow with authors, references, folders and history. The
[native Library example](../tutorials/native-library.md) covers actual file-backed
creation and reopening through the currently verified native scripting API.
