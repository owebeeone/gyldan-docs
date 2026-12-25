# Errors, contention and retries

Start by identifying the operation and its outcome. An exception does not
universally mean that nothing happened, especially during commit or native
namespace operations.

## Common application mistakes

| Symptom | What to check |
| --- | --- |
| Unknown concept/property/instance | The selected database and handle, spelling, UUID and historical version |
| Wrong value or reference target | Property definition, tagged reference syntax, and concept inheritance |
| Fixed/read-only handle | Use a writable live session for changes; historical views are read-only |
| No transaction | Put mutations inside `with handle.transaction():` |
| Transaction already open | End the existing attempt; do not nest the scripting transaction context |
| Database selection refused | Inspect catalog inventory and use one explicit selector |
| Read-only open refused as `not_trusted` | The open-lock file may be missing, for example from a partial copy; one writable open recreates it ([recovery and backups](recovery-and-backups.md#normal-reopening)) |
| Writer busy | Another attempt owns the required unit's writer authority |
| Session closed | Open a fresh session and obtain new handles |

The native Engine validates reference targets by concept identity and inheritance.
A Manager derived from Person can satisfy a Person target; an unrelated Book
cannot. The same rule applies to FolderEntry-derived membership.

## Python boundary

Core Py defines named classes such as `NotThere`, `NotAcceptable`, `NotAllowed`,
`WriterBusy`, `DatabaseRefused`, `CommitOutcomeUnknown` and `StagingIOError`.
Providers supporting that full contract preserve machine-readable reasons and
failure context.

Shared Py's CoreHandle adapter now connects the native provider to ObjectHandle
and the generated object model. The captured baseline exercises Core Py
conformance and preserves typed journal staging/unknown-outcome classification
and cleanup diagnostics. Earlier dictionary-only scripting checkpoints may
instead expose model errors as `RuntimeError` or `ValueError`; use the installed
adapter's version and evidence when depending on typed mappings.

The provider baseline does not inject an actual UnitFiles append failure.
Successful contract/mapping tests do not establish every native failure path.
The plugin preserves native catalog refusal reasons and original Files
I/O/capability details on its bound surfaces.

For a native `OSError`, retain `errno`, `filename`, and, where present,
`operation`, `native_category` and `unsupported_capability`. For example,
An unsupported Windows creation route can expose `operation == "sync_folder"` and
`unsupported_capability == True`. Retrying the same unsupported operation will
not provision the missing capability.

## Transaction failure outcomes

1. **Body validation failure:** the transaction context attempts rollback and
   preserves the original exception. Correct the input before trying again.
2. **Proven noncommitted staging I/O:** the full Engine/provider protocol restores
   the failed unit's starting view, ends the failed attempt through its defined
   acknowledgment, and can recover a fresh writer before another attempt.
3. **Unknown commit outcome:** do not repeat the application operation until the
   outcome is resolved through the provider's documented mechanism.

A generic `OSError`, error message or phase guessed from a stack trace is not
proof of known noncommit. The native CLI reports failures with a nonzero exit;
it does not expose a complete transaction-outcome resolution command. Preserve
the error and relevant identities rather than adding an automatic retry loop.

## Writer contention

Multiple writable sessions can stay open. Writer authority is scoped to a
handle, so write transactions on different handles can proceed concurrently.
Merge can require authority on both source and destination. Creating a child
and merging changes also need Main's writer. An open transaction on Main,
including one in the same session, makes them raise `WriterBusy` for Main.

Starting a transaction tries the handle's writer lock once. A contested
lock raises `WriterBusy` with reason `writer_busy` before the transaction
starts. Applications that choose to retry control the delay.

An incompatible-format writable open can raise `DatabaseRefused` with
reason `busy` when another session blocks recovery. Close the other session
and retry the open. The first attempt leaves the journal and working copy
intact. See [recovery and backups](recovery-and-backups.md#normal-reopening)
for the database-open and format regions.

## Useful incident information

Record the package and native component revisions, platform/compiler details,
database/handle UUIDs, selected version, exact failing operation, error attributes
and diagnostic log path. Include whether the failure was during begin, staging,
commit, rollback, open or recovery. This makes failure reports useful without
claiming an outcome that the provider did not establish.

See [recovery and backups](recovery-and-backups.md) and
[qualification status](../releases/status.md).
