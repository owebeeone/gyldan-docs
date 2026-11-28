# Transactions and visibility

A transaction belongs to a handle. It combines pending model changes into one
commit or discards them on rollback. Published snapshots remain stable while a
writer prepares new state.

## Work with generated objects

```python
with handle.transaction() as transaction:
    dune = handle.create("Book", title="Dune", pages=412)
    dune.pages = 413
committed_change = transaction.change_number
```

Object attributes and collection views participate in the same transaction.
Normal context-manager exit flushes changes and commits. A body exception
cancels pending changes. A commit failure propagates to the caller and must not
be treated as a successful write.

Do not nest transaction context managers on the same handle. Start a new
transaction only after the previous attempt has ended.

Sessions serialize write transactions on the same handle. Independent
handles can have active writers at the same time. If another session already
owns the writer lock, transaction start raises `WriterBusy` immediately.
See [writer contention](../operations/errors.md#writer-contention).

## Reads during a transaction

Generated object reads can see the transaction's pending values. Query execution
can flush staged object changes into the active provider transaction so its
conditions evaluate the pending view. That is still uncommitted state; a later
rollback discards it.

```python
with handle.transaction():
    dune.title = "A working title"
    books = query(handle.get_class("Book"))
    assert books.where(books.title == "A working title").first() is dune
```

The example assumes imports from `gyldan` and an existing generated Book object.
The separate NativeHandle scripting API has different enumeration behavior:
its `records` method scans a committed snapshot. Do not apply that method's
rules to generated-object queries.

## Stable transaction-start ancestry

A transaction captures its read view, including selected ancestor changes, at
start. Later parent commits do not retarget that baseline. Its pending writes
are read over the captured state.

Change numbers are local to a handle. Use the transaction object's
`change_number` after successful exit for that operation's acknowledgment.
`handle.get_version()` returns a complete view coordinate; a live view may
advance after another writer commits. Rollback and no-op attempts do not add
committed changes.

## Failures and external effects

A rejected model edit is different from an I/O failure whose commit outcome is
uncertain. Do not blindly retry every write that raised. Preserve the provider's
exception/outcome evidence and follow its recovery procedure.

The object layer has a typed known-staging-failure contract: live object and
collection state roll back, failed-attempt acknowledgment is explicit and a
new transaction can use the same session. This does not convert uncertain
commit failures into known noncommit.

Database rollback cannot undo external actions such as sending mail. Plan their
ordering relative to the acknowledged commit. See [rollback](../recipes/rollback.md)
for an ordinary body-exception example.
