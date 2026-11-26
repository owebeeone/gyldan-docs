# Core provider API

Core now supplies the model-facing API. Implement `HandleProvider<ModelTraits>`
and `StorageProvider<ModelTraits>` and expose the value facades `Handle` and
`Storage`. Provider methods are pure virtual: an incomplete backend cannot
silently inherit placeholder behavior. Core owns no concrete database, lock,
allocator, file, process identity or recovery implementation.

`BasicHandle<Traits>` and `BasicStorage<Traits>` select their collaborators through
`ModelTraits`: values, keys, conditions, versions, runtime database identity,
initial properties, readings, definition metadata, cursors, history coordinates
and property references, plus the history cursor facade. A substitute domain
must supply mutually compatible
DTOs and its Query binding. Default aliases use the implemented Core foundation.

## Detached migration assessment

`set_migration_runner` configures an idle endpoint. Fixed captures keep their
captured runner, and a null runner clears an idle endpoint. A provider can
prepare and check a schema proposal from committed views without a transaction.
Prepared changes and assessments retain provider-owned pins. A provider verifies
the opaque issuer before using that state. Digest values describe the pinned
proposal, topology and observed reads.

`check_migrations` streams owned rows to an optional sink and returns a typed
summary. A false sink return stops assessment after the delivered row. The
summary is eligible when the scan completes with zero blocking rows. The
runner receives two distinct records during each invocation. The old reader is
immutable, and the target is detached. Callbacks may read; supported provider
mutations refuse before changing endpoint state.

## Handle and session lifetimes

A Handle owns a shared provider. Copying a Handle shares transaction and close
state. `fixed()` and `at(ChangeNumber/Version)` return independent view values.
Moving a Handle leaves a value whose use is refused by `no_provider`.

`database_uuid()` is persisted logical identity. `database()` is a
`DatabaseIdentity`, allocated with `create()` and retained by the owning runtime
database. Backends share that token between sessions of the same runtime
database and use a new token for a separately copied database. Token ownership
prevents identity reuse while handles exist. Equality checks runtime database,
handle UUID and pinning; fixed handles also compare their complete Versions.
It performs provider calls so session/fork guards still apply to self-comparison.

The provider must check session validity on every operation, including identity
and state inspection: explicit session close, fork, stale-after-I/O and rebuild
rules remain provider responsibilities. A logical handle close is a different
operation that stops writes while preserving reads. Do not implement those
rules solely with a facade cache.

## Model operations

The provider seam includes identity/version/pinning, historical/fixed views,
child creation/listing, logical close, transaction start/commit/rollback,
concept identity/name/inheritance, atomic instance creation, single-property
reads, keyed writes/removals/key listing, definition inspection, local store
properties, queries/listings, instance/property history and merges.

`try_get` returns absence only for a missing slot of a visible instance. The
facade's `get` turns absence into `KeyError(missing_value)`; unknown instances
must already have been rejected by the provider. `find_concept` similarly maps
an absent optional lookup to `unknown_concept`. No property gathering is added.
`reading` must capture raw value and definition metadata in one view; it never
materializes a default. Providers perform mutation validation atomically.

History APIs retain layer-qualified changes and do not invent a global clock.
[History navigation and captured snapshots](HISTORY_API.md) implement the settled
CORE-147/148 API: transaction navigation is receiver-local, while item history
uses recorded visibility and preserves local overrides. Merge/schema and
listing policies still named as open remain separate requirements decisions. Bootstrap numbering is settled:
root creation is unnumbered, the recorded builtin transaction commits as root
change 1, and the ready root is returned only afterward. A changing user
transaction then commits as change 2; no-change commits return the current
number. Children inherit built-ins without a separate local bootstrap.
Child creation through a parent with an open transaction refuses both modes
with `StateError(transaction_open)` before UUID, journal, factory or storage
effects; the parent's pending writes and open transaction remain unchanged.
The API expresses the remaining open policies without selecting them here.

`Storage::transaction_outcome(handle, transaction)` is diagnostic only. Its
provider must have sufficient evidence before reporting non-commit, preserve
I/O errors, and never retry or search another logical database.

CORE-149 requires same-session continuation after a proven noncommitted staging
append I/O failure. Existing instances/wrappers restore the failed transaction's
pinned start view; this is not CORE-143's retained-pending stale session. Keep a
rollback-only transaction open until commit/rollback reports its latched cause
and ends it. The next begin may use the same storage and handle after internal
journal writer replacement/recovery. Never resume the stopped writer or require
the caller to reconstruct existing objects. Bindings must distinguish this
transition without parsing error text and invalidate wrapper caches even when
an intermediate flush error is caught. See [staging I/O recovery](STAGING_IO_RECOVERY.md).

## Captured queries

`ViewIdentity` contains runtime database identity, a complete Version and an
optional opaque UUID identifying a session-only pending revision. It is not a
reopen token. `QueryMetadata` owns distinct matching and class-schema view
identities and a finite graph of concept descriptors, ancestry and typed property
metadata. Concept descriptors are unique; ancestry is complete and acyclic.
Definitions and schema target closure remain the provider's responsibility.

A `QueryResult` owns a shared immutable metadata object, its instance UUID,
actual concept UUID and explicit `SchemaAvailability`. An available result
requires a descriptor; an absent result explicitly reports a staged concept
without a class-schema descriptor. No database lookup is needed to inspect it.

The metadata owns a substitutable `ViewGuard`. The backend uses that guard to
refuse use after explicit session close/fork while retaining permitted stale
reads across recovery. The guard also owns/pins any backend resources needed
for those guarantees. Borrowed descriptor references remain valid only while
the metadata owner and its permitted session lifetime remain valid.

`InstanceCursor` owns a move-only CursorProvider. `next()` returns optional
QueryResults and checks unique UUIDs, consistent matching/schema views and
permanent exhaustion. The provider still checks session validity even after
exhaustion. Capturing membership, pending schema/values and descriptors before
the first result is the provider's responsibility, not work deferred to a live
lookup while iterating.

## Reusable conformance

Include `<gyldan/core/conformance/suite.h>` only in provider test executables and
link GoogleTest. The production target does not depend on GoogleTest or Testing.
A World has a printable static `name`, `create()` and `reopen()`, each returning
`std::unique_ptr<core::Storage>`. Both methods address the World's own database;
create is fresh, reopen opens that same database. Returned storage/handle values
own their provider lifetimes independently of the World's wrapper objects.

```cpp
namespace gyldan::core::conformance {
using Worlds = ::testing::Types<MemoryWorld, SharedWorld>;
INSTANTIATE_TYPED_TEST_SUITE_P(Backends, CoreConformance, Worlds);
}
```

The 16 registered cases cover bootstrap/reopen identity, root change-1 bootstrap,
first changing user commit 2, independent child numbering, transaction refusals,
child-creation refusal with preserved parent pending writes,
rollback/no-change commits, raw absence/null and detached definitions, fixed
views, overlay/COW visibility, independent writers, store property locality,
query membership/metadata capture including rolled-back pending creations,
canonical keys/any-entry looks, history/merge tombstones, atomic refusal,
inheritance cycles, logical close and a 1,000-step seeded map-oracle run with
periodic reopening. Every template body is compiled in Core's own checks.
No fake provider is registered as a conforming database.

Concrete providers must execute this suite and add their platform/recovery,
writer-contention, read-only, fork, stale snapshot, rebuilding and I/O-fault
fixtures. Those checks require provider capabilities beyond create/reopen.
These include CORE-149 staging rollback, wrapper invalidation and successful
new-transaction retry through the same still-open session after writer recovery.
Core's own API seam tests and compiled suite are not evidence of a database
implementation passing these behaviors.
## Core-Py capture and inspection additions

The native Python provider uses `snapshot(SnapshotState::visible)` to retain an
immutable read-only view including accepted pending changes. Later writes or
rollback cannot retarget it. `SnapshotState::committed` retains the transaction's
starting committed view, as `fixed()` does. These are runtime captures, not new
historical change numbers or durable records.

`view_identity()` exposes the captured version, opaque pending revision and,
where a transaction is present, its actual attempt UUID and typed
`RevisionNumber`. The UUID remains stable through that transaction; the revision
counts accepted operations. This permits cache freshness checks without reading
stored property values. Committed captures have no pending transaction identity.

`closure()` reports the persisted unit closure through `ClosureState`, including
when another alias closed it. `changed_properties(LayerChange)` returns the
effective selectors of that publication; the coordinate must belong to the
receiver's captured ancestry and must not exceed its visible frontier. It does
not flatten item history or compare unrelated handle-local counters.

`ancestor(handle_uuid)` returns a read-only capture of that ancestor's suffix of
the receiver's current captured ancestry. It does not consult a newer live
parent view. An identity outside that ancestry is refused. This lets Core-Py
nominate a layer's own history without accidentally filtering the child's
coalesced visible-item history or observing parent commits beyond a transaction.

