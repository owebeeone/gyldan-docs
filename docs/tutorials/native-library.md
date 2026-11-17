# Native scripting Library example

This tutorial creates a real native database with authors, books and a reading
folder. It then demonstrates rollback, committed history and reopening. Start
with a fresh `./library-data` catalog on a platform that supports creation; see
[installation](../getting-started/installation.md).

This lower-level native interface returns UUID strings and dictionaries. For
application code using generated classes, attributes and query expressions,
start with the [main Library tutorial](library.md).

The [runnable version](../downloads/native_library.py) accepts an explicit fresh catalog
path. From a checkout of the documentation repository:

```sh
python examples/native_library.py /path/to/fresh-library-data
```

## The complete example

Save the following as `native_library_inline.py` and run `python native_library_inline.py` in the environment
where the Shared wheel is installed:

```python
from gyldan_shared import Catalog

catalog = Catalog("./library-data")

with catalog.create("library") as database:
    database_id = database.database_id()
    handle = database.get_handle("main")

    # FolderEntry and Folder are ordinary concepts. Install them once.
    with handle.transaction():
        handle.install_folders()

    # Schema is transactional data, with explicit reference targets.
    with handle.transaction():
        handle.define_concept("Author", {"born": "number"},
                              extends=("FolderEntry",))
        handle.define_concept("Book", {
            "title": {"property_type": "string", "required": True},
            "pages": "number",
            "author": {
                "property_type": "concept_instance",
                "required": True,
                "target_concept": "Author",
            },
        }, extends=("FolderEntry",))

    with handle.transaction():
        frank = handle.create_record("Author", {
            "name": "Frank Herbert", "born": 1920,
        })
        dune = handle.create_record("Book", {
            "name": "Dune", "title": "Dune", "pages": 412,
            "author": {"$ref": frank},
        })
        reading = handle.create_record("Folder", {"name": "Reading"})
        handle.add_to_folder(reading, dune)
    first_data_change = handle.last_commit

    # An exception in the body cancels these pending edits.
    try:
        with handle.transaction():
            handle.set(dune, "pages", 999)
            raise ValueError("Cancel this edit")
    except ValueError:
        pass
    assert handle.record(dune)["properties"]["pages"] == 412

    with handle.transaction():
        handle.set(dune, "pages", 500)
    updated_at = handle.last_commit
    assert handle.record(dune)["properties"]["pages"] == 500
    assert handle.at(first_data_change).record(dune)["properties"]["pages"] == 412

    print("Database:", database_id)
    print("Book:", dune)
    print("Data changes:", first_data_change, updated_at)

# The first session is now closed. These are new native session/handle objects.
with catalog.open(database_id=database_id, read_only=True) as database:
    handle = database.get_handle("main")
    current = handle.record(dune)
    author_id = current["properties"]["author"]["$ref"]
    assert handle.record(author_id)["properties"]["name"] == "Frank Herbert"
    assert current["properties"]["pages"] == 500

    old = handle.at(first_data_change)
    assert old.record(dune)["properties"]["pages"] == 412
    print("Books:", handle.records("Book"))
    print("Versions:", tuple(handle.versions()))

    # Read the entire folder traversal through one committed view.
    view = handle.at(handle.change)
    for membership in view.record(reading)["keyed"].get("entries", []):
        print("Reading:", view.record(membership["value"]["$ref"]))
```

UUIDs and change numbers are returned by the database; applications should not
guess them. The script's assertions describe the important behavior. The
database files remain after the process exits. Running the creation script
again with the same database name refuses the collision. To inspect the existing
database later, use `catalog.open(name="library")`.

## Why the schema has these pieces

`Author` and `Book` both inherit `FolderEntry`, which supplies the `name`
property and makes their instances eligible for folders. `Book.title` is a
required text property. `Book.author` is a required reference targeting Author,
so a reference to an unrelated Book cannot satisfy it.

The reference stores Frank's UUID. The author record is still an independent
record; copying its text into every book is unnecessary. A derived Author
concept can also satisfy the target through inheritance.

Schema definition and data creation happen in separate transactions to make
their purposes visible. Both use the same normal commit mechanism. The builtin
`concept` and `property` concepts make schema itself queryable data.

## Understand the two reads

The live handle reads current state. A historical handle created by
`at(first_data_change)` reads the recorded state for that local change and is
read-only. It does not undo the successful update to 500 pages.

`last_commit` identifies this wrapper's acknowledged commit. `change` reads the
current view and may advance after another writer commits. Capture the commit
acknowledgment when you need a precise checkpoint for later use.

## Continue from the CLI

With the script's database still present:

```sh
gyldan-shared --catalog ./library-data --database library concepts
gyldan-shared --catalog ./library-data --database library list Author
gyldan-shared --catalog ./library-data --database library list Book
gyldan-shared --catalog ./library-data --database library list Folder
gyldan-shared --catalog ./library-data --database library versions
```

Use `show RECORD_UUID --at CHANGE_NUMBER` to read one of the printed versions.
The [historical-read recipe](../recipes/historical-reads.md) covers repeatable
inspection, and [folder concepts](../concepts/folders.md) explain membership
graphs and cycles.
