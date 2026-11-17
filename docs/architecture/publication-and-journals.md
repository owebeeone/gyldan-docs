# Publication, journals and history

A transaction checkpoint is the complete state from which a view can be read
and a new attempt can begin. It is more than a single model-tree address.

## A consistent published state

The composed storage state includes the allocator position, object-table radix
state and next ID, model directory/tree roots with their binding state, and a
link to the preceding checkpoint. Transaction ancestry records which ancestor
changes were visible when the attempt began.

These pieces are published together. A read must not combine a new UUID tree
with an old object-resolution table or an allocator state that cannot interpret
its allocations. Unchanged copy-on-write roots and subtrees can be shared.

On rollback, the private candidate is abandoned and the prior published state
remains authoritative. Provider-specific reuse and cleanup preserve previously
published allocations and readers.

## Three different records of activity

| Mechanism | Purpose |
| --- | --- |
| Logical model records | Reproduce accepted schema/data effects and their captured identities/views |
| Native Journal framing | Validate and recover native transaction assemblies and commit positions |
| Diagnostic logs | Explain operations and failures to people and monitoring tools |

Diagnostic logging can be disabled without replacing the transaction journal.
A diagnostic message saying an operation started is not a commit receipt.

Shared retains opaque native journal positions with its publication metadata.
Treat those positions as provider-owned values rather than turning their bytes
into a guessed model change number. Model change numbers are local to handles.

## Visibility and durability

Shared coordinates the journal and mapped candidate so a successful visible
publication has the required preceding journal evidence. Its recovery controller
can catch a working set up to journal-authoritative state, rebuild candidates,
and activate a validated replacement.

The native providers use integrity-checked publication metadata and lineage
evidence. The exact byte layout belongs to the provider API/version; application
code should not calculate offsets or patch transaction-head bytes. Alignment
alone is not an atomicity or physical power-loss guarantee.

## Failure outcomes

A proven staging I/O failure is distinct from a commit whose outcome is unknown.
Engine's known-noncommit protocol restores the failed unit's transaction-start
view and retains an end acknowledgment before a fresh attempt. Recovery of a
stopped native writer runs under newly acquired authority.

An unknown commit outcome must retain its uncertainty until resolved through
the appropriate provider mechanism. It cannot be translated into “rolled back”
merely because an exception reached the application. The later native Core Py
adapter preserves typed staging/unknown-outcome classification and cleanup
diagnostics. Its baseline does not inject an actual UnitFiles append failure;
type mapping and native fault-path acceptance are distinct evidence. See
[error handling](../operations/errors.md).

## Historical views

`at(change)` selects a read-only historical view. Transaction navigation stays
within the selected handle unless another handle is explicitly nominated.
Instance/property history can reconstruct the view through captured ancestry,
subject to overlay/COW semantics. It is not a global sort of unrelated local
transaction numbers.

Opening an old view does not publish a restoration. A destructive restore is a
separate operation and is not exposed by the current native CLI.
