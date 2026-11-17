# Versions and historical objects

Each handle numbers its own committed transactions. A complete Version includes
its own coordinate and the selected ancestor coordinates. Local change numbers
from unrelated handles cannot be globally ordered as timestamps.

## Capture a generated-object view

```python
from gyldan import instance_id

saved_version = handle.get_version()
old = handle.at(saved_version)
old_dune = old.get(instance_id(dune))
original_pages = old_dune.pages

with handle.transaction() as changed:
    dune.pages = 500
assert old_dune.pages == original_pages
```

A historical ObjectHandle supplies generated objects and classes for its
captured view/schema. It is read-only and does not rewrite current data. Read
related records through that same historical handle for a coherent inspection.

For a precise acknowledged write, retain `transaction.change_number` after a
successful transaction exit. `handle.at(change_number)` selects a receiver-local
change; `handle.at(version)` accepts a complete version coordinate.

Closing a session invalidates its historical handles too. A persistent provider
can reopen the database and create a new historical handle; closed Python
wrappers are not retargeted to that new connection.

## Previous transaction versus previous item state

Transaction navigation in a selected handle is different from the previous
state of a particular instance or property. The broader Core contract exposes
both notions, with explicit layer/view coordinates. ObjectHandle's public
facade currently exposes `get_version` and `at`; do not invent a
`handle.previous_change()` method on that facade.

The native scripting subset separately provides `previous_change()` and
`versions()`, and its CLI exposes `versions` and `--at previous`. That asks for
the prior local transaction, not the last transaction that touched this Book.

## Overlay and COW history

An overlay can incorporate a later parent change between local transactions.
Recorded ancestry tells which parent state each transaction saw. A COW child
continues to use its creation-time parent view. A Book's visible item history
can therefore include parent and child changes according to the selected mode;
it is not obtained by comparing their independent local numbers.

## CLI inspection of persistent native data

```sh
gyldan-shared --catalog ./data --database library versions
gyldan-shared --catalog ./data --database library list Book --at previous
gyldan-shared --catalog ./data --database library show BOOK_UUID --at 4
```

Replace the placeholders with that database's UUID/change. Early versions may
precede the schema or record, so lookup can fail normally. No destructive
restore operation is implied. See [historical reads](../recipes/historical-reads.md)
and the [native scripting example](../tutorials/native-library.md).
