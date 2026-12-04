# Python migration API

`gyldan.migrations` is the application API for evolving fields and validators
on an existing concept. Use a writable `gyldan.ObjectHandle` when publishing or
materializing conversions. Prepare and assess on an idle handle before opening
the publication transaction.

This page describes the GyldanDB alpha migration API with the `require_repair`
default. Build and install `gyldan-core-py` and `gyldan-python` from the same
coordinated alpha workspace checkout that contains this default in both
components. Use the provider and dependencies from that checkout. The
[generated Python reference](python.md) lists the entry-point signatures.

The locked workspace in the Phase 5 qualification used the earlier
`retain_existing` default. An existing install built from those revisions
needs an explicit `validator_policy="require_repair"` for strict approval.
Check the active policy in the Python environment you plan to use before
following an example that omits it.
[Phase 5 qualification and evidence](https://github.com/owebeeone/gyldan-wz/blob/main/dev-docs/IMPLEMENTATION_STATUS.md#phase-5-acceptance)

The examples on this page run in order, each continuing from the one before,
on the in-memory Reference provider from `gyldan-test-py`. The same calls
work with a native Shared `ObjectHandle`. The
[runnable tutorial](../downloads/schema_migrations.py) runs the longer worked
flow against either provider.

## Entry points

| Call | Input and effect |
| --- | --- |
| `install(handle)` | Install the migration vocabulary in the active writable transaction. Commit that transaction before preparing a proposal. Returns `None`. |
| `configure_runner(handle)` | Set the built-in `PythonMigrationRunner` on the idle endpoint. Returns `None`. |
| `configure_runner(handle, runner)` | Use the supplied runner on the idle endpoint. Pass `None` to clear it. A reopened endpoint that needs to execute stored Python must have a suitable runner configured. |
| `prepare_schema_change(handle, proposal)` | Normalize the proposal and capture the committed publishing view. Returns `PreparedMigration`. A transaction already open on that handle is refused. |
| `check_migrations(prepared, *, report=None)` | Assess the prepared change against the committed views. Returns `MigrationReport`. An optional callback consumes each `MigrationReportRow`. This operation opens no writer and stores no conversions. |
| `stage_schema_change(transaction, prepared, token)` | Stage the schema and Migration record together in the supplied active transaction. Returns `None`. The caller commits or rolls back. The transaction must belong to the same endpoint at the assessed base and the token must come from that exact prepared object. |
| `run_migrations(handle, concept)` | Stage pending conversions for visible records of the concept and its derived concepts. Pass a concept name or an object for the concept from the same handle. Requires an active writable transaction. Returns the count newly converted by this call. Already staged or applied records are excluded. |
| `migration_view(record)` | Inside a callback, expose the tagged-value view of the generated `old` or `new` record for typed keys and explicit slot operations. |

The `install`, `stage_schema_change` and `run_migrations` functions borrow the
caller's transaction. A failed conversion or validation in a bulk run
discards that run's batch and preserves earlier pending work in the attempt.
If the exception leaves a transaction context, the context rolls back that
transaction. See [transactions and visibility](../concepts/transactions.md).

### Check the default before publishing

This example checks the policies selected by the installed facade and Core Py
when the caller omits the policy. It prepares on the idle handle and stops
before assessment or publication if either component uses the earlier default.

```python
from gyldan import ObjectHandle, concept, concept_property, instance_id
from gyldan.migrations import (
    PythonMigrationRunner,
    check_migrations,
    configure_runner,
    install,
    migration_view,
    prepare_schema_change,
    run_migrations,
    stage_schema_change,
)
from gyldan_core.migrations import MigrationProposal, ValidatorRetention
from gyldan_testing import MemoryStorage

root = MemoryStorage().get_handle("root")
handle = ObjectHandle(root)
configure_runner(handle)                      # trust stored Python on this endpoint

@concept(name="Reading")
class Reading:
    celsius: float

with handle.transaction():
    install(handle)                           # once per database, then commit
    handle.define(Reading)
with handle.transaction():
    reading = handle.create("Reading", celsius=21.5)
reading_id = instance_id(reading)

@concept(name="Reading")
class ReadingInKelvin:
    kelvin: float = concept_property(required=True)

to_kelvin = """\
class ToKelvin:
    def migrator(self, old, new):
        new.kelvin = old.celsius + 273.15
"""

prepared = prepare_schema_change(handle, {
    "name": "celsius_to_kelvin",
    "definition": ReadingInKelvin,
    "migrator": {"source": to_kelvin, "class_name": "ToKelvin"},
})
target = prepared.proposal
typed = MigrationProposal(target.subject_concept, target.name, target.target_graph)
if (
    target.validator_policy is not ValidatorRetention.REQUIRE_REPAIR
    or typed.validator_policy is not ValidatorRetention.REQUIRE_REPAIR
):
    raise RuntimeError("Use a coordinated alpha workspace with the require_repair default")

report = check_migrations(prepared)           # on the idle handle
assert report.complete and report.eligible

with handle.transaction() as transaction:
    stage_schema_change(transaction, prepared, report.token)

with handle.transaction():
    assert run_migrations(handle, "Reading") == 1
assert reading.kelvin == 294.65
```

## Proposals

Pass a mapping with the fields below. The `definition` names an existing
concept and supplies its target declared fields. A field in that concept's
own definition that is omitted from the target is removed. Inherited fields
are carried separately. Advanced callers can pass a typed
`gyldan_core.migrations.MigrationProposal` with an explicit target graph.

| Key | Meaning | Default |
| --- | --- | --- |
| `definition` | A `@concept` declaration for the target definition of the existing concept. Use `@concept(name="ExistingName")` if the Python class has a different name. | Required |
| `name` | Identifier stored with the migration. | `"migration"` |
| `migrator` | A mapping with exactly `source` and `class_name`. Supply Python source text and the converter class it defines. Preparing this mapping requires a configured runner to capture the runtime manifest. | `None` |
| `validator_policy` | `"require_repair"` blocks publication while affected stored values fail the proposed validator. Explicitly select the deprecated `"retain_existing"` option to keep an unchanged invalid value under the retention rules. New assignments must satisfy the validator and required conversions must succeed under either policy. | `"require_repair"` |
| `depends_on` | UUIDs of committed Migration records required by this proposal. | Empty |
| `input_definitions` | UUIDs of the source field definitions used by the converter. | Empty |
| `output_definitions` | UUIDs of the target field definitions the converter is authorized to write. | Empty |

For a scripted merge that maps selected fields across a transition, declare the
exact input and output definition UUIDs. Use the committed schema descriptors for
inputs and `prepared.proposal.target_graph` for normalized target descriptors.
If target UUIDs were assigned during preparation, you can use
`dataclasses.replace` on `prepared.proposal` to add the declarations, then
prepare and assess that typed proposal again. Use the resulting prepared object
and its token when staging.

A proposal without a converter changes the declared fields only. This one adds
an optional field. The default validator policy also applies to typed proposals.

```python
@concept(name="Reading")
class CheckedReading:
    kelvin: float = concept_property(required=True)
    site: str

strict = prepare_schema_change(handle, {
    "name": "add_site",
    "definition": CheckedReading,
})
assert strict.proposal.name == "add_site"
```

## Reports and retries

| Field on `MigrationReport` | Meaning |
| --- | --- |
| `complete` | The requested assessment completed. |
| `eligible` | The report can authorize staging. |
| `blocking_count` | Number of blocking findings. |
| `counts` | Pairs of `MigrationOutcome` and count. |
| `token` | The assessment token for this eligible report, or `None`. |

The optional `report(row)` callback returns `True` to continue or `False` to
stop. A stopped scan is incomplete and supplies no staging token. Use the
callback to collect or display rows. Keep model writes and transaction
operations outside the callback.

Each row identifies its database, handle UUID and label, committed version,
record and actual concept, and the relevant definition, property, key,
migration and step when available. `outcome` is one of
`passes_unchanged`, `passes_after_conversion`, `repair_required`,
`conversion_failed` or `unreadable`. Check `reason` and
`blocks_publication` alongside the outcome. For example, a retained invalid
value can require repair without blocking publication.

Collect rows through the callback, read the counts, and stage with the token
of the complete report. A callback that returns `False` stops the scan.

```python
rows = []

def collect(row):
    rows.append(row)
    return True                               # False stops the scan

report = check_migrations(strict, report=collect)
assert report.complete and report.eligible and report.token is not None
print(report.blocking_count, {outcome.value: count for outcome, count in report.counts if count})
for row in rows:
    print(row.record == reading_id, row.outcome.value, row.reason, row.blocks_publication)

stopped = check_migrations(strict, report=lambda row: False)
assert not stopped.complete and stopped.token is None

with handle.transaction() as transaction:
    stage_schema_change(transaction, strict, report.token)
```

An intervening write or topology change can invalidate the assessment. If
staging or commit refuses a stale token, end the failed attempt if still
active, then prepare and check again before opening another write
transaction. Treat uncertain I/O outcomes according to the provider's
[recovery rules](../operations/recovery-and-backups.md).

| Error or reason | What to check |
| --- | --- |
| `transaction_open` or `no_transaction` | Prepare and check on an idle handle. Stage in the supplied active attempt and bulk-convert in an active writable attempt. |
| `migration_token_stale` or `migration_capture_changed` | Check endpoint, transaction base and token ownership, then reassess if the capture changed. |
| `migration_runner_unavailable`, `migration_runtime_mismatch` or `migration_dependency_changed` | Check runner configuration and the expected runtime and module manifest. |
| `migration_requires_write` | A live read needs conversion on a read-only endpoint. Use a writable endpoint for the conversion. |
| `MigrationFailed` | Inspect the migration, handle and record UUIDs, phase, property or key where applicable, and the original Python cause when available. |
| `SchemaChanged` | Refresh the affected schema view and assess the proposed change against the current definitions. |
| `migration_dependency_missing` or `migration_conflict` | A merge lacks a compatible approved path or complete selection, or encounters incompatible interpretations. A refused hop leaves the parent unchanged. |

## Converter and runner

Define `migrator(old, new)` on the named class. The runner supplies generated
objects for the exact source and target definitions. Read the immutable
`old` object and assign to `new`. Compatible fields may already be carried
into `new`. Treat both objects as callback-scoped. For explicitly tagged
reads and writes, use `migration_view(old)` or `migration_view(new)`.
The old view offers `get` and `keys`, and the new view also offers `set`
and `remove`.

Enable execution only for stored Python you trust. The built-in runner can
be constructed as `PythonMigrationRunner(*, modules=(), resolver=None)`.
Pass declared module names in `modules`. The optional `RuntimeResolver`
supplies `environment_digest()` and `module_digest(name)` for host
attestation. Omission uses the built-in local resolver. Preflight can run
the converter to validate a detached candidate. Keep it free of database
mutations, transaction lifecycle calls and external side effects.

A converter that reads tagged values imports `migration_view` in its own
source. Here the runner is given explicitly, and the converter reads the old
record through its view and assigns the new field directly.

```python
@concept(name="Reading")
class LabelledReading:
    kelvin: float = concept_property(required=True)
    site: str
    label: str

labelled = """\
from gyldan.migrations import migration_view

class AddLabel:
    def migrator(self, old, new):
        source = migration_view(old)          # tagged values, by stored name
        kelvin = source.get("kelvin")
        assert source.keys("kelvin") == ()
        new.label = f"{kelvin.value:.1f} K"
"""

configure_runner(handle, PythonMigrationRunner(modules=()))
with_label = prepare_schema_change(handle, {
    "name": "add_label",
    "definition": LabelledReading,
    "migrator": {"source": labelled, "class_name": "AddLabel"},
})
label_report = check_migrations(with_label)
assert label_report.complete and label_report.eligible
with handle.transaction() as transaction:
    stage_schema_change(transaction, with_label, label_report.token)
with handle.transaction():
    assert run_migrations(handle, "Reading") == 1
assert reading.label == "294.6 K" or reading.label == "294.7 K", reading.label
print(reading.label)

```

!!! warning "Alpha converters are record-local"
    All record data used by a converter must come from the record being
    migrated. This applies to another record on the same handle, a reference
    followed to a different record, and records visible only on a parent,
    child, overlay or COW handle. The callback surface can permit cross-record
    reads. Their correctness is unsupported even if preflight succeeds.
    Resolve multi-record inputs in application code and commit the chosen
    values onto the records before assessment.

## Live reads, history and direct-parent merge

- A live read of an old record can stage its conversion in the active
  transaction or start a migration transaction on a writable idle handle.
  It does not commit. Finish the attempt with commit or rollback, or adopt
  a read-started attempt with a normal transaction context. An existing live
  reference follows the converted values. A fixed historical view keeps its
  captured definition and data.
- Committing records the converted values and their receipts. Reopen and
  journal replay restore committed results without executing the converter
  again. Rollback discards pending conversions. Publish each schema transition
  separately. A lazy record can then traverse the approved ordered chain in
  one conversion transaction.
- An assessment follows every direct or transitive live link to the publisher.
  Each checked receiver is pinned at its exact graph version. Two occurrences
  of a shared ancestor can supply different revisions. A COW link fixes its
  complete captured subtree at birth.
- A mixed receiver migrates values from the occurrences that supplied the
  record, schema and inputs. A committed conversion writes its outputs on the
  receiver. A fixed view taken before the change retains its captured schema
  and values. Publication checks all affected live receivers, including those
  linked through a secondary parent.
- Merge is evaluated one direct parent at a time against its prospective
  schema, including eligible definitions staged by that hop. Where conversion
  is required, the receiver needs its own approved exact path and sufficient
  selection. Include the full declared inputs for mapped fields, including
  applicable keyed and scalar slots. A successful hop writes only the parent.
  The child's local state stays unchanged and its effective view follows
  ordinary handle semantics. See [handles and layers](../concepts/handles.md).

A live read stages its conversion in the open transaction, rollback discards
it, and a fixed view taken before the change keeps the earlier definition.
Clearing the runner at the end stops stored Python from running on this
endpoint.

```python
fixed = handle.at(handle.get_version()).get(reading_id)

@concept(name="Reading")
class RoundedReading:
    kelvin: float = concept_property(required=True)
    label: str
    rounded: int = concept_property(required=True)

rounding = """\
class Round:
    def migrator(self, old, new):
        new.rounded = round(old.kelvin)
"""

rounded = prepare_schema_change(handle, {
    "name": "round_kelvin",
    "definition": RoundedReading,
    "migrator": {"source": rounding, "class_name": "Round"},
})
rounded_report = check_migrations(rounded)    # before the write transaction opens
with handle.transaction() as transaction:
    stage_schema_change(transaction, rounded, rounded_report.token)
published = handle.get_version()

with handle.transaction():
    assert reading.rounded == 295             # the live read stages the conversion
    handle.rollback()                         # and rollback discards it
assert handle.get_version() == published

with handle.transaction():
    assert reading.rounded == 295             # staged again, committed this time
assert handle.get_version() != published

assert fixed.label == "294.6 K" and not hasattr(fixed, "rounded")

configure_runner(handle, None)                # stored Python no longer runs here
```

Start with the [worked examples and pitfalls](../tutorials/schema-migrations.md).
