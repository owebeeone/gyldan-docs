# Python migration API

`gyldan.migrations` is the application API for evolving fields and validators
on an existing concept. Use a writable `gyldan.ObjectHandle` when publishing or
materializing conversions. Prepare and assess on an idle handle before opening
the publication transaction.

This page covers the qualified GyldanDB alpha migrations on `main`. Use
coordinated component revisions. The earlier provider baseline in the
[generated Python reference](python.md) predates this API.
[Qualified workspace and evidence](https://github.com/owebeeone/gyldan-wz/blob/eff2fb5a082eb6b837ad497dcc12492ab2d5afdb/dev-docs/IMPLEMENTATION_STATUS.md) ·
[Python facade source](https://github.com/owebeeone/gyldan-python/blob/837818a18845235531629ef524023a61ace6fd69/src/gyldan/migrations.py)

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
| `validator_policy` | Use `"retain_existing"` to permit an existing invalid value to remain under the retention rules, or `"require_repair"` to block publication until affected values pass. New assignments must satisfy the validator under either policy. | `"retain_existing"` |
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
- An overlay uses its effective source values, including local overrides. A
  conversion it commits writes its output locally. Those output fields
  shadow later parent writes, while untouched fields retain normal inheritance.
  A COW child keeps its captured birth ancestry and publishes its own local
  changes. A later parent migration does not become authority for that child.
- Merge is evaluated one direct parent at a time against its prospective
  schema, including eligible definitions staged by that hop. Where conversion
  is required, the receiver needs its own approved exact path and sufficient
  selection. Include the full declared inputs for mapped fields, including
  applicable keyed and scalar slots. A successful hop writes only the parent.
  The child's local state stays unchanged and its effective view follows
  ordinary handle semantics. See [handles and layers](../concepts/handles.md).

Start with the [worked examples and pitfalls](../tutorials/schema-migrations.md).
