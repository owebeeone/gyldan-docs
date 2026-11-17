# Read repeatable generated objects

Capture one version and use its ObjectHandle for the whole inspection:

```python
from gyldan import instance_id

saved_version = handle.get_version()
view = handle.at(saved_version)
old_book = view.get(instance_id(dune))
print(old_book.title, old_book.author.name)
```

The generated Book and its referenced Author are read through the captured view.
Later commits do not retarget them. The view is read-only; assigning attributes
through it is refused.

## Revisit an acknowledged transaction

```python
with handle.transaction() as transaction:
    dune.pages = 500
saved_change = transaction.change_number

old = handle.at(saved_change)
assert old.get(instance_id(dune)).pages == 500
```

The number belongs to the selected handle. Retain the database identity and
handle identity alongside it for a persistent workflow. A complete Version,
returned by `get_version`, includes the selected ancestry coordinates.

Shared can reopen the database and produce a fresh historical ObjectHandle.
Reopening does not revive wrappers from a closed session. The optional explicit
reference backend in the runnable tutorial has no persistence across owner
lifetimes; it is not the native example's fallback.

## Native CLI inspection

```sh
gyldan-shared --catalog ./data --database library versions
gyldan-shared --catalog ./data --database library show BOOK_UUID --at 4
```

Replace the placeholders with values from that native database. `--at previous`
means the previous local transaction, not the last transaction that touched the
selected object. Historical reads never restore old data over current data.
See [Versions](../concepts/versions.md) for the API distinctions.
