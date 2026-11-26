# Read index

Each open database keeps a read index in process memory. It remembers what
reads of committed data found, and the schema facts worked out from them, so
that repeated reads do not go back to storage. It is on by default and needs
no configuration.

Use this page to check that the index is working, to measure what it is doing,
or to rule it out when diagnosing a problem.

## What it does and does not do

- It never changes what a read returns. A read answered from the index returns
  what the same read of storage returns.
- It is never written to disk and is not shared between processes. Each open
  database in each process has its own, and it is gone when the database is
  closed.
- A commit adds to it. It does not have to be rebuilt after a transaction, in
  this process or another.
- Reads inside an open transaction see that transaction's own pending writes
  first, as they always have. Pending writes are never kept in the index.
- It applies to property reads, key listings, concept listings, schema lookups
  and the queries built on them.

It does not speed up history calls, such as an instance's history or a tracked
graph selection's first evaluation. Those read each change's stored lists and
are not served by the index.

## Check that it is on

```python
from gyldan_shared import Catalog

with Catalog("./data").open(name="library") as database:
    state = database.read_index_statistics()
    print(state["built"], state["enabled"])
```

Both are `True` for a standard build. `built` is `False` only for an engine
compiled without the index, and then `enabled` is `False` as well.

## Read the counters

`read_index_statistics()` returns a dictionary of counts since the database
was opened. Take it before and after the work you want to measure and
subtract.

```python
with Catalog("./data").open(name="library") as database:
    handle = database.get_handle("main")
    before = database.read_index_statistics()
    for name in ("concept", "property"):
        handle.get_concept(name).get_property_definitions()
    after = database.read_index_statistics()
    served = after["hits"] - before["hits"]
    fetched = after["fetches"] - before["fetches"]
    print(f"{served} served from the index, {fetched} read from storage")
```

| Entry | Meaning |
| --- | --- |
| `built` | Whether the engine was built with the index. |
| `enabled` | Whether this open database's index is on. |
| `hits` | Values served from the index. |
| `fetches` | Values read from storage and then kept. |
| `derived_hits` | Schema facts served from the index. |
| `derived_computed` | Schema facts worked out and then kept. |
| `absorbed_changes` | Committed transactions the index has caught up on. |
| `history_fetches` | Times a read fetched change lists in order to catch up. |
| `restarts` | Times one handle's index dropped what it held and started again. |
| `value_drops` | Times one handle's index shed its kept values at its bound. |
| `bypass_switched_off` | Reads that went to storage because the index is off. |
| `bypass_no_stamp` | Reads of a view layer that is not entitled to use the index. |
| `bypass_older_stamp` | Reads through a view captured before the handle's history was reloaded. |
| `bypass_below_range` | Reads of a version older than the index covers. |
| `bypass_catching_up` | Reads that went to storage while the index could not catch up. |

What to expect:

- The first read of a value is a fetch. Reading it again is a hit.
- After a commit, `absorbed_changes` rises on the next read. Values the commit
  did not touch are still hits.
- A historical view older than the first one read through the index counts
  under `bypass_below_range`. It is correct and reads storage directly.
- `restarts` should stay at or near zero in ordinary use. A steadily rising
  count means the index is being emptied repeatedly and is worth reporting.
- `value_drops` rises only when one handle's index holds more than about a
  million kept values. The values are read again on demand.

## Switch it off and on

```python
with Catalog("./data").open(name="library") as database:
    database.set_read_index(False)   # every read now goes to storage
    ...
    database.set_read_index(True)
```

`set_read_index` takes a `bool` and affects that open database only.
Switching off drops everything the index holds, so switching it back on starts
empty. Use it to compare timings, or to confirm that a result does not depend
on the index. If a read returns something different with the index off, that
is a defect: please report it with the counters from both runs.

## Building without it

The index is a build option of the engine, `GYLDAN_ENGINE_READ_INDEX`, which
is `ON` by default. Configuring a native build with
`-DGYLDAN_ENGINE_READ_INDEX=OFF` compiles the engine, and everything built on
it, without the index. Then `built` and `enabled` are both `False` and
`set_read_index` has no effect.

## Memory

The index grows with what is read and with what is committed while the
database is open. It is bounded per handle by a count of kept values and a
count of change marks, and per database by a count of schema states. At a
bound it sheds entries and reads them again when asked. These bounds are not
configurable from Python.

See the [Python reference](../reference/python.md) for the two methods, and
[the request lifecycle](../architecture/request-lifecycle.md) for where the
index sits in a read.
