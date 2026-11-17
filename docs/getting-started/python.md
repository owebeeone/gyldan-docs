# Python quickstart: native generated objects

The primary Python application interface is `gyldan.ObjectHandle`. Shared now
implements its Core Py provider contract, while YIDL templates generate classes
from committed schema. Applications use attributes, references and query
expressions over native files.

Install `gyldan-shared-py` and `gyldan-python` with their declared dependencies.
See [installation](installation.md) for source builds and creation capabilities.
Use a fresh supported native catalog/database for this example.

## Create a database, schema and generated records

```python
from gyldan import ObjectHandle, instance_id, query
from gyldan_shared import Catalog

catalog = Catalog("./quickstart-data")
with catalog.create("example") as database:
    database_id = database.database_id()
    handle = ObjectHandle(database.get_handle("main"))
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
    dune_id = instance_id(dune)

    Book = handle.get_class("Book")
    assert isinstance(dune, Book)
    books = query(Book)
    assert instance_id(books.where(books.title == "Dune").first()) == dune_id
    print(dune_id, dune.title, dune.pages)
```

Concept and property metadata are generated objects too. Commit schema before
creating instances of its generated class. `handle.create("Book", ...)` returns
a generated Book; direct `Book(...)` construction is not record creation.

## Reopen and update

The previous context closed the native session. Obtain new generated objects
from the new session:

```python
with catalog.open(database_id=database_id) as database:
    handle = ObjectHandle(database.get_handle("main"))
    dune = handle.get(dune_id)
    assert dune.pages == 412
    with handle.transaction() as updated:
        dune.pages = 500
    print(updated.change_number)
```

Assignments require a transaction. Normal exit commits; a body exception cancels
pending edits. Commit errors propagate and need their own outcome handling.

## Read an earlier generated object

```python
with catalog.open(name="example", read_only=True) as database:
    handle = ObjectHandle(database.get_handle("main"))
    current = handle.get(dune_id)
    old = handle.at(created_change).get(dune_id)
    assert current.pages == 500
    assert old.pages == 412
```

The historical handle is read-only and retains its own version/schema. It does
not restore old values over the current database. Session close invalidates
its generated wrappers too.

Continue with the [Library tutorial](../tutorials/library.md) for authors,
references, folders, rollback and a complete runnable create/reopen program.
The reference-provider example is an explicit optional route, never a native
failure fallback. The [lower-level native scripting walkthrough](../tutorials/native-library.md)
remains useful for CLI-style dictionary records.
