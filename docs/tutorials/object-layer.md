# Generated Python objects and queries

The `gyldan-python` package presents concept instances as generated Python
objects. Properties become attributes and query expressions use those classes.
The example below uses `gyldan-test-py`, the in-memory reference provider. Its
contents are not a persistent Shared database.

Shared now implements the same Core Py contract, so the generated-object
workflow can run over native files too. This page deliberately selects the
reference provider to explain the object facade in isolation. The
[main Library tutorial](library.md) demonstrates the persistent Shared connection
and close/reopen verification.

The [runnable version](../downloads/object_layer.py) contains this complete flow.
From a documentation checkout with its dependencies installed, run:

```sh
python examples/object_layer.py
```

## Install the object-layer example

If the packages are available from your configured index:

```sh
python -m pip install gyldan-python gyldan-test-py
```

From a workspace checkout, install their local sources instead:

```sh
python -m pip install ./gyldan-core-py ./gyldan-test-py ./gyldan-python
```

The object package also installs its declared YIDL and Astichi dependencies.
No native C++ module is needed for this reference-provider example.

## Define a class through concept metadata

```python
from gyldan import ObjectHandle, instance_id, query
from gyldan_testing import MemoryStorage

storage = MemoryStorage()
handle = ObjectHandle(storage.get_handle("example"))

with handle.transaction():
    book_concept = handle.create("concept", name="Book")
    book_concept.properties["title"] = handle.create(
        "property", name="title", property_type="string", required=False
    )

with handle.transaction():
    dune = handle.create("Book", title="Dune")
    hobbit = handle.create("Book", title="The Hobbit")

books = query(handle.get_class("Book"))
assert books.where(books.title == "Dune").first() is dune
assert dune.title == "Dune"
print(instance_id(dune), dune.title)
```

Concept metadata is committed before the example asks for instances of its
generated class. The class is derived from the schema visible in that handle;
it is not a separately maintained Python model definition.

The query uses `books.title` as a property expression. It is different from
reading `dune.title`, which accesses a particular record. Queries and their
metadata carry view information so the generated class can match the result's
schema.

## Add folder behavior

The following extends the same script:

```python
from gyldan.folders import install_folders, allow_in_folders, add, entries

install_folders(handle)
with handle.transaction():
    allow_in_folders(handle.get_concept("Book"))

with handle.transaction():
    shelf = handle.create("Folder", name="Reading")
    # Obtain Book wrappers from this handle's current schema.
    current_dune = handle.get(instance_id(dune))
    add(shelf, current_dune)

assert any(instance_id(item) == instance_id(dune) for item in entries(shelf))
```

`install_folders` creates ordinary schema when neither folder concept is
present. The object helper manages its installation transactions, so call it
outside your own transaction. NativeHandle's similarly named helper has a
different calling convention: the caller supplies its transaction.

Folder helpers require objects from the same view and a concept inheriting
FolderEntry. After changing schema, obtain wrappers in the current handle view
rather than assuming an older generated wrapper has acquired new class facts.

This tutorial demonstrates the object facade and its reference provider. Native
file ownership, durability, recovery and the native CLI are covered by the
Shared documentation and have separate acceptance boundaries.
