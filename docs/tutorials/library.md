# Build a Library with generated Python classes

Gyldan's Python object layer generates classes from committed concept metadata
using YIDL templates. A Book record is a generated `Book` object: read `book.title`,
assign `book.pages`, follow `book.author`, and build conditions with `query(Book)`.
Applications do not need to pass record dictionaries through their normal code.

The model workflow below runs over the native Shared Core Py adapter. The
[runnable Library example](../downloads/library.py) makes provider selection
explicit, creates a database, closes it, then verifies generated objects after
reopening:

```sh
python examples/library.py --backend shared --path ./library-data --database library
```

Use a fresh catalog/database, or pass `--existing` with a prepared database that
does not already define these concepts. Native creation follows the selected
release's filesystem capabilities. The qualified baseline retained expected
Windows creation refusals; newer Windows creation support has separate evidence.
See [installation](../getting-started/installation.md).

The optional reference demonstration is selected explicitly:

```sh
python examples/library.py --backend reference
```

That route is in memory and creates no Shared files. It is never selected
because a native open/create failed. The earlier dictionary-based native
scripting walkthrough remains available as [Native Library](native-library.md).

## Connect the native generated-object provider

```python
from gyldan import ObjectHandle, instance_id, query
from gyldan import folders
from gyldan_shared import Catalog

catalog = Catalog("./library-data")
database = catalog.create("library")
handle = ObjectHandle(database.get_handle("main"))
```

Shared supplies the Core Py provider contract; ObjectHandle supplies generated
Python objects and query expressions. Applications install gyldan-python and its
YIDL/Astichi runtime dependencies. They do not compile a Book-specific YIDL file
before using this model.

The complete runnable example uses context managers for native session lifetime.
For this step-by-step explanation, keep the session open through the model
operations below and close it in the final step.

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

## Close and reopen generated objects

Keep persistent identities and acknowledged changes rather than retaining
wrappers from a closed session:

```python
database_id = database.database_id()
book_id, shelf_id = instance_id(dune), instance_id(shelf)
database.close()

with catalog.open(database_id=database_id, read_only=True) as reopened:
    objects = ObjectHandle(reopened.get_handle("main"))
    current_book = objects.get(book_id)
    old_book = objects.at(created_change).get(book_id)
    assert current_book.pages == 500
    assert old_book.pages == 412
    assert current_book.author.name == "Frank Herbert"
    reopened_shelf = objects.get(shelf_id)
    assert [instance_id(entry) for entry in folders.entries(reopened_shelf)] == [book_id]
```

The reopened Book and Author are generated objects over the persisted native
state. Closing a session invalidates its old model/cursor/history wrappers;
reopening supplies new wrappers. The explicit reference example has no file
persistence and does not claim this close/reopen behavior across owner lifetimes.
