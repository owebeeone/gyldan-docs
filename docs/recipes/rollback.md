# Cancel generated-object edits

Use a transaction to group edits whose partial publication would be incorrect.
A normal exception in its body cancels pending attribute/collection changes:

```python
before = dune.pages
try:
    with handle.transaction():
        dune.pages = 999
        raise ValueError("The import row is invalid")
except ValueError:
    pass
assert dune.pages == before
```

The example assumes a generated Book object with a pages value. It deliberately
catches an application validation exception; it is not a pattern for swallowing
all native I/O failures.

## Publish several generated records together

```python
with handle.transaction() as transaction:
    first = handle.create("Book", title="Dune", pages=412)
    second = handle.create("Book", title="The Hobbit", pages=310)
change = transaction.change_number
```

Both creations belong to one commit. If the body is rolled back, neither new
record becomes committed. Wrappers created by the abandoned transaction become
invalid; do not retain them as valid reference targets.

Queries can flush staged object changes into the active provider transaction.
That flush does not commit them: a later rollback still cancels the attempt.
The object layer also restores its local working values after cancellation.

## Keep commit-outcome failures distinct

The transaction context propagates commit errors. An I/O exception does not
always prove noncommit, so do not retry every failure blindly. Preserve the
provider's typed exception/outcome evidence and follow its recovery procedure.

Database rollback cannot undo an email or other independently persistent side
effect. Plan their ordering relative to the acknowledged commit.
