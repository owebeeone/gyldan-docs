# Handles, overlays and copy-on-write

A handle identifies a logical layer and its view of data. It is also the unit
to which a transaction belongs. Its persisted UUID is different from a runtime
Python wrapper or a filesystem segment address.

The native scripting API opens the root with `database.get_handle("main")`.
Existing child UUIDs can be selected through the underlying handle lookup.
The native Core Py provider supports single-parent COW/overlay child handles
and merges. ObjectHandle wraps compatible child handles as generated-object
views. Multiple-parent native inheritance remains unsupported, and the CLI
still does not expose child creation or merge commands.

## The two child modes

| Mode | Parent data visible to the child |
| --- | --- |
| Overlay | Later parent changes can become visible between operations/transactions. |
| COW | The selected parent view is captured when the child is created. |

Both modes can hold local changes. Overriding an inherited field does not create
a new unrelated record identity. A transaction captures the ancestry it starts
with and reads that fixed view plus its own pending writes; a parent commit
during the transaction does not move the transaction's baseline.

This distinction matters for history. In an overlay, a Book's visible history
can include a parent author edit between two child title edits. A COW child
whose creation predates that author edit continues to see its captured parent
state. The recorded ancestry determines the view, rather than comparing local
change numbers from different handles.

## Identity and presentation order

Creation order is local to layers. The agreed combined presentation puts child
committed identities first, then nearest ancestors, and pending identities last,
with each identity once. An override does not move the inherited identity.
New identities brought into a parent by a merge append there in their source
relative order. There is no implied globally shared creation counter.

## Merges are transactions

Each merge validates one receiving parent's prospective schema and publishes
its effects as one change. In the qualified alpha migration API, a merge that
needs conversion uses the receiving parent's approved path and a complete
selection of its required inputs. An incompatible hop refuses atomically.

An overlay that commits a conversion owns the fields it wrote. A COW child
keeps its birth ancestry and can publish a local migration against that
view. See [migration-aware reads and merges](../reference/migrations.md#live-reads-history-and-direct-parent-merge).

Use only the layer operations exposed by your chosen provider and release. The
[Library tutorial](../tutorials/library.md) uses generated objects over Shared
with explicit provider selection; the [native scripting tutorial](../tutorials/native-library.md)
retains the lower-level dictionary interface.

## Session lifetime

A model handle retains its database wrapper for native access, but explicit
session close is terminal for that session's operations. A handle from a closed
session does not become valid when another session opens the same database.
Obtain new live/historical handles through the new session. Shared's native
writer and process checks also remain in force; do not treat an inherited
post-fork wrapper as a fresh database connection.
