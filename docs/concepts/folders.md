# Gyldan folders

A Gyldan Folder is an ordinary database object containing references. It does
not correspond to a filesystem directory or move segment/journal files. Entries
can belong to several folders, and folders can contain other folders, so
membership forms a graph with possible cycles.

## Use generated Folder and entry objects

```python
from gyldan import folders

folders.install_folders(handle)
with handle.transaction():
    book = handle.create("concept", name="Book")
    folders.allow_in_folders(book)
    book.properties["title"] = handle.create(
        "property", name="title", property_type="string", required=False
    )

with handle.transaction():
    shelf = handle.create("Folder", name="Reading")
    dune = handle.create("Book", name="Dune", title="Dune")
    folders.add(shelf, dune)

assert folders.contains(shelf, dune)
print([entry.name for entry in folders.entries(shelf)])
```

The object-layer installation helper manages its own schema transactions, so
call it outside an application transaction. It returns the generated FolderEntry
and Folder classes. A concept eligible for membership inherits FolderEntry;
`allow_in_folders` adds that relationship through ordinary schema data.

FolderEntry supplies an optional name. Folder inherits it and adds a keyed
reference map called entries, targeting FolderEntry. An unrelated concept with
a coincidentally named field does not satisfy that target constraint.

## Membership and traversal

```python
with handle.transaction():
    folders.remove(shelf, dune)
assert dune.title == "Dune"
```

Removal changes membership and leaves the target object intact. The helper
requires generated objects from the same view. After a schema change or when
crossing views, look records up in the target view before adding them.

`folders.walk(folder)` visits reachable entries with a visited-UUID set, so
cycles do not cause an infinite walk. Use objects from one captured historical
handle when the traversal must be repeatable.

## Native scripting and CLI

The native scripting helper also installs the ordinary FolderEntry/Folder
schema, but its calling convention differs: the caller supplies the transaction,
and membership values use UUID references. That path is documented in
[Native Library](../tutorials/native-library.md).

The CLI provides `folders-install`, `folder-create`, `folder-add` and
`folder-remove`. Its UUID arguments correspond to the same model relationships;
it does not run the Python generated-object helpers internally.
