# Evolve a concept with Python migrations

A schema migration changes the fields or validators of an existing concept.
Record IDs, concept identity and committed history are preserved. The database
stores the converter's Python source and class name in a Migration record
linked to the exact old and new definitions.

The three examples use the in-memory Reference provider and the Python
`ObjectHandle` API. Build and install `gyldan-python`, `gyldan-core-py`,
`gyldan-test-py` and their declared dependencies from a coordinated GyldanDB
alpha workspace checkout where both Python layers default to `require_repair`.
For native Shared, use a Shared build from the same checkout. The locked
Phase 5 qualification used the earlier `retain_existing` default. Verify
the default in the Python environment you plan to run this tutorial in.
[Check the default before publishing](../reference/migrations.md#check-the-default-before-publishing)

If your conversion depends on other records or handles, start with
[what to avoid](#what-to-avoid).

The [runnable version](../downloads/schema_migrations.py) contains this
complete flow with its checks, for either provider:

```sh
python examples/schema_migrations.py --backend reference
python examples/schema_migrations.py --backend shared --path /path/to/fresh-catalog
```

## Split one field into two

Set up a fresh database, install migration support and keep a fixed view of the
original record. Configure the runner on the idle handle. It will execute
trusted stored Python.

```python
from gyldan import ObjectHandle, concept, concept_property, instance_id
from gyldan.migrations import (
    check_migrations,
    configure_runner,
    install,
    prepare_schema_change,
    run_migrations,
    stage_schema_change,
)
from gyldan_testing import MemoryStorage

database = MemoryStorage()
root = database.get_handle("root")
handle = ObjectHandle(root)
configure_runner(handle)

@concept(name="Run")
class OriginalRun:
    title: str
    duration_seconds: int

with handle.transaction():
    install(handle)
    handle.define(OriginalRun)

with handle.transaction():
    run = handle.create("Run", title="Nightly run", duration_seconds=125)

run_id = instance_id(run)
old_run = handle.at(handle.get_version()).get(run_id)
```

Declare the target definition under the existing concept name. The converter
reads the immutable old record and assigns the two required fields on the new
record. Gyldan carries compatible values such as `title`. A negative or missing
duration fails preflight because this converter cannot produce a valid target.

```python
@concept(name="Run")
class SplitRun:
    title: str
    whole_minutes: int = concept_property(required=True)
    remaining_seconds: int = concept_property(required=True)

source = """\
class SplitDuration:
    def migrator(self, old, new):
        seconds = old.duration_seconds
        if seconds is None or seconds < 0:
            raise ValueError("Expected a nonnegative duration")
        new.whole_minutes, new.remaining_seconds = divmod(seconds, 60)
"""

proposal = {
    "name": "split_duration",
    "definition": SplitRun,
    "migrator": {"source": source, "class_name": "SplitDuration"},
}
prepared = prepare_schema_change(handle, proposal)
report = check_migrations(prepared)
assert report.complete and report.eligible and report.token is not None

with handle.transaction() as transaction:
    stage_schema_change(transaction, prepared, report.token)
```

Preflight runs before the write transaction. Its eligible token authorizes
staging. Successful exit from the transaction publishes the schema and Migration
record together. The existing live reference `run` follows the new definition
when it is read. A read-triggered conversion is pending work in its transaction.

```python
published = handle.get_version()
with handle.transaction():
    assert (run.whole_minutes, run.remaining_seconds) == (2, 5)
    handle.rollback()

assert handle.get_version() == published
assert old_run.duration_seconds == 125

with handle.transaction():
    assert run_migrations(handle, "Run") == 1
    assert run_migrations(handle, "Run") == 0

assert instance_id(run) == run_id
assert (run.whole_minutes, run.remaining_seconds) == (2, 5)
assert old_run.duration_seconds == 125
```

The first rollback discards the record conversion. The already committed schema
remains published. The bulk call then converts the record in the next
transaction. Its second call returns zero because the record is already staged.
Rollback of the original **publication** transaction would have discarded the
schema and Migration record together.

## Add a field with a default

Continue from the split example. A compatible optional addition can use an
ordinary schema edit. With no stored assignment, a read uses the declared
default and leaves the record's change number alone.

```python
@concept(name="Run")
class RunWithMode:
    title: str
    whole_minutes: int = concept_property(required=True)
    remaining_seconds: int = concept_property(required=True)
    execution_mode: str

fixed_run = handle.at(handle.get_version()).get(run_id)
last_record_change = root.last_change_number(run_id)

with handle.transaction():
    definition = handle.define(RunWithMode)
    definition.properties["execution_mode"].default = "batch"

before_read = handle.get_version()
assert run.execution_mode == "batch"
assert root.last_change_number(run_id) == last_record_change
assert handle.get_version() == before_read
assert not hasattr(fixed_run, "execution_mode")
```

## Preview a validator before publishing

This example adds a nonnegative rule for `Task.estimate_hours`. An overlay
already has an invalid estimate. Both views contain the **same record ID**
with their own effective values. Preflight assesses each view separately.

```python
from gyldan_core import HandleEnum, NotAcceptable
from gyldan_core.migrations import MigrationOutcome
from gyldan_core.validation import value

@concept(name="Task")
class OriginalTask:
    estimate_hours: int

@concept(name="Task")
class CheckedTask:
    estimate_hours: int = concept_property(validator=value >= 0)

with handle.transaction():
    handle.define(OriginalTask)
with handle.transaction():
    task = handle.create("Task", estimate_hours=4)

task_id = instance_id(task)
overlay = ObjectHandle(root.create_handle(HandleEnum.OVERLAY))
with overlay.transaction():
    overlay.get(task_id).estimate_hours = -2

proposal = {"name": "nonnegative_estimate", "definition": CheckedTask}
strict = prepare_schema_change(handle, proposal)
blocked = check_migrations(strict)
assert blocked.complete and not blocked.eligible and blocked.token is None

rows = []

def collect(row):
    rows.append(row)
    return True

retained = prepare_schema_change(
    handle, {**proposal, "validator_policy": "retain_existing"}
)
stopped = check_migrations(retained, report=lambda row: False)
assert not stopped.complete and stopped.token is None

report = check_migrations(retained, report=collect)
assert report.complete and report.eligible and report.token is not None
assert any(
    row.record == task_id
    and row.handle == overlay.get_version().layers[0].handle_uuid
    and row.outcome == MigrationOutcome.REPAIR_REQUIRED
    and row.reason == "validator_failed"
    and not row.blocks_publication
    for row in rows
)

with handle.transaction() as transaction:
    stage_schema_change(transaction, retained, report.token)

with overlay.transaction():
    estimate = overlay.get(task_id)
    assert estimate.estimate_hours == -2
    try:
        estimate.estimate_hours = -2
    except NotAcceptable as error:
        assert error.reason == "validator_failed"
    else:
        raise AssertionError("Expected the explicit invalid assignment to fail")
    estimate.estimate_hours = 2

with handle.transaction():
    assert task.estimate_hours == 4
assert overlay.get(task_id).estimate_hours == 2
```

The default `require_repair` policy blocks publication while affected stored
values fail the new validator. The deprecated `retain_existing` option can
preserve an unchanged invalid value when selected explicitly. New assignments
must pass the new validator under either policy.

## What to avoid

**Keep every converter's data inputs on the record being migrated.** This is
the supported alpha scope, including when two records are visible from the
same handle. A lookup through a reference, a query for a second record, or
opening another handle to retrieve a value takes the conversion outside that
scope. Some such reads are possible through Python. Their results have no
correctness guarantee. For example, a live overlay and its parent can see
different settings, and a COW child keeps its birth view of the parent.
Preflight eligibility provides no guarantee for a converter that joins those
views or reads other records.

If a Run's conversion depends on a setting in another handle, resolve it in
ordinary application code before preflight:

1. Choose the source handles and committed versions. Read the settings and
   resolve differences explicitly.
2. In an ordinary transaction on the handle whose data you will migrate, write
   the chosen input onto each affected Run, for example
   `offset_seconds_at_cutover`. Account for any views with local overrides.
   Commit the inputs before preparing the proposal.
3. Have the converter read `old.duration_seconds` and
   `old.offset_seconds_at_cutover` from the same Run. If the chosen settings
   change before publication, update those inputs and assess again.

Application code owns the ordering and reconciliation of those separate handle
transactions. For workflows that join, split or update multiple records, use
ordinary application transactions. Passing a concept to `run_migrations` runs
a record-local converter for each selected record and still follows this rule.

Also avoid these mistakes:

- Opening a transaction, writing to the database, or performing external side
  effects inside `migrator`. Preflight can invoke it as a trial, and rollback
  cannot undo external actions. Read `old` and stage output through `new`.
- Preparing or checking inside the staging transaction, or trying to reuse a
  stale token. End the failed attempt, prepare again and check the fresh view
  before opening another write transaction.
- Enabling a runner for untrusted stored code, or relying on live reads to
  commit conversions. Use an explicit transaction or finish the transaction
  opened by the read.

See the [Python migration API](../reference/migrations.md) for report fields,
runner configuration, retained history and receiving-parent merge rules.
