# Build a Library with generated Python classes

Gyldan's Python object layer generates classes from committed concept metadata
using YIDL templates. A Book record is a generated `Book` object: read `book.title`,
assign `book.pages`, follow `book.author`, and build conditions with `query(Book)`.
Applications do not need to pass record dictionaries through their normal code.

This tutorial separates the model workflow from provider selection. Its runnable
[Library example](../downloads/library.py) currently selects the reference
provider explicitly:

```sh
python examples/library.py --backend reference
```

The reference provider is in memory and creates no Shared files. The native
Shared-to-ObjectHandle adapter is being connected; use a native factory only
once that full provider path is qualified. There is no automatic memory fallback
when opening native storage fails. The verified native scripting walkthrough is
preserved separately as [Native Library](native-library.md).

## Select an explicit provider

For the currently runnable reference path:

```python
from gyldan import ObjectHandle, instance_id, query
from gyldan import folders
from gyldan_testing import MemoryStorage

storage = MemoryStorage()
handle = ObjectHandle(storage.get_handle("main"))
```

`ObjectHandle` consumes the Core Py provider contract. The model code below uses
only its public generated-object operations. A qualified native adapter can
supply that contract without changing how an application works with Book and
Author objects.

## Define concepts through generated metadata objects

Install the folder ontology first. The object-layer helper manages its own
installation transactions, so call it outside an application transaction:

```python
folders.install_folders(handle)

with handle.transaction():
    author_concept = handle.create("concept", name="Author")
    folders.allow_in_folders(author_concept)
    author_concept.properties["born"] = handle.create(
        "property", name="born", property_type="number", required=False
    )

    book_concept = handle.create("concept", name="Book")
    folders.allow_in_folders(book_concept)
    book_concept.properties["title"] = handle.create(
        "property", name="title", property_type="string", required=True
    )
    book_concept.properties["pages"] = handle.create(
        "property", name="pages", property_type="number", required=False
    )

with handle.transaction():
    book_concept.properties["author"] = handle.create(
        "property", name="author", property_type="concept_instance",
        required=True, target_concept=author_concept
    )
```

Concept and property definitions are generated `Concept` and `Property` objects.
`properties` is an ordinary reference map. The second schema transaction makes
the already committed Author concept an explicit target of Book.author.
Both concepts inherit FolderEntry, which supplies `name` and folder eligibility.

## Create generated records and follow references

```python
with handle.transaction() as created:
    frank = handle.create("Author", name="Frank Herbert", born=1920)
    dune = handle.create("Book", name="Dune", title="Dune", pages=412,
                         author=frank)
    shelf = handle.create("Folder", name="Reading")
    folders.add(shelf, dune)
created_change = created.change_number

Book = handle.get_class("Book")
Author = handle.get_class("Author")
assert isinstance(dune, Book)
assert isinstance(frank, Author)
assert dune.author.name == "Frank Herbert"
assert dune.pages == 412
```

`handle.create("Book", ...)` returns an instance of the generated Book class.
Class construction is owned by the object layer; calling `Book(...)` directly
is not the record-creation API. Reference properties accept compatible generated
objects rather than application-written UUID tags.

## Query with class-backed expressions

```python
books = query(Book)
found = books.where(books.title == "Dune").first()
assert instance_id(found) == instance_id(dune)

large_books = books.where(books.pages >= 400)
print([book.title for book in large_books])
print([entry.name for entry in folders.entries(shelf)])
```

`books.title` describes a property expression; `dune.title` reads a specific
instance. The expression is evaluated through the selected provider. Using
this API does not promise that every condition has a physical index plan.

## Roll back, commit and read history

```python
try:
    with handle.transaction():
        dune.pages = 999
        raise ValueError("Cancel this edit")
except ValueError:
    pass
assert dune.pages == 412

with handle.transaction() as updated:
    dune.pages = 500
assert updated.change_number is not None
assert dune.pages == 500

old = handle.at(created_change)
old_dune = old.get(instance_id(dune))
assert old_dune.pages == 412
assert old_dune.author.name == "Frank Herbert"
print(old.get_version())
```

The transaction object supplies `change_number` after a successful exit. That
is the acknowledgment for this transaction. `get_version()` returns a complete
view coordinate; it can include selected ancestor changes.

A historical ObjectHandle produces generated objects for its captured schema
and view. It is read-only and does not overwrite current data. When reading
several related records, obtain them through that same historical handle.

## Provider lifetime and persistence

Close the selected storage/session when the application finishes:

```python
storage.close()
```

The reference example's data disappears when its owner is discarded. Native
creation, database selection and reopening are covered by the
[native scripting walkthrough](native-library.md) while the complete native
ObjectHandle adapter is qualified. Never replace a failed native connection
with MemoryStorage implicitly: that would change the persistence contract.
