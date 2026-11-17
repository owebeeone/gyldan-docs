# gyldan-core design

Status: 17 November 2026. Foundation, shared Query binding, provider interfaces,
generated record codec and initial reusable conformance suite are implemented.
See [implementation status](IMPLEMENTATION_STATUS.md) for delivered scope and
provider acceptance still required. Historical proposed names below are
superseded by [provider API](PROVIDER_API.md) and [record encoding](RECORD_ENCODING.md).
[Requirements](REQUIREMENTS.md) are authoritative. New API names, wire tags and
semantic choices explicitly called proposals below remain design proposals;
they are not changes to requirements. See the workspace
[brief](../../dev-docs/DESIGN_BRIEF.md) and
[contract record](../../dev-docs/DEPENDENCY_CONTRACTS.md).

The query contracts implement Python requirements PY-27 and
PY-37 through PY-41: explicit condition trees, eager builder validation and
iteration-start views including a transaction's flushed object edits.

The [foundation API](FOUNDATION_API.md) is implemented and
[platform-validated](VALIDATION.md) as of 17 November: values, keys, numbers,
logical identities, errors and builtins. Remaining interfaces in this design
remain pending. The [Core–Query binding API](QUERY_BINDING_API.md) specifies
the implemented shared aliases, factory facade, borrowed reader and error boundary.

## Responsibility and implementation boundary

This repository defines the C++ database model, its abstract caller interface,
the logical records that reproduce it, and tests that all implementations must
pass. Its production dependencies are **gyldan-base** for UUIDs, bytes, typed
quantities, byte-order operations and `Damaged`, and **gyldan-bigint** for
arbitrary signed integers, and **gyldan-query** for the shared condition API
and evaluation semantics. Query remains independent of core. The external `taut` tool defines and generates the
record schema/types and deterministic CBOR codec required by CORE-75. Its
minimal generated build integration must be verified before implementation
relies on any undeclared runtime support. Core has no store, engine, filesystem, journal framing,
Python, YIDL or platform dependency.

An implementation agent may add headers, unit tests, conformance headers,
fixtures and local build/package metadata in this repository. Changing another
repository or an external package requires separate coordination. This design
task itself changes documentation only.

Core owns the database model and logical serialization; Query owns condition
representation and evaluation semantics. Engine executes these contracts;
memory/shared own assembling concrete databases. Python owns conversion to the
Python contract and generated object behavior. Test-only dependencies are
gyldan-testing and GoogleTest; neither becomes part of the runtime interface.

## Modules and public form

Use small header-only components under `include/gyldan/core/`, with a public
umbrella header containing includes rather than implementation:

| Header group | Contents and boundary |
| --- | --- |
| `identities.h`, `numbers.h` | Unit/transaction identities, change numbers, typed positions, read-version tokens; no stored pointer forms. |
| `value.h`, `key.h` | Owning logical variants, normalization, equality, ordering and checked extraction. |
| `definition.h`, `builtins.h` | Property-definition values and the finite bootstrap manifest. |
| `condition.h` | Re-exports/configures Query-owned immutable Condition, Look, Test, Bound and operator tags for Core values/keys (CORE-41, CORE-120). No duplicate AST. |
| `errors.h` | Named error categories/reasons, distinct from byte damage. |
| `handle.h`, `storage.h`, `cursor.h` | Public values and abstract implementation boundaries. |
| `records.taut`, generated record headers, `record_codec.h` | One schema owns logical record/commit choice types and deterministic CBOR; core adapters enforce decode limits and named validation errors. |
| `conformance/` | Reusable model tests parameterized by a factory/world. |

The settled handle-as-value choice supersedes the requirements' illustrative
owning-pointer returns. A `Handle` value shares a lifetime-managed abstract
implementation; copying it shares transaction and close state. `fixed()` and
`at()` create new read-only view values, rather than changing the original.
The virtual implementation boundary is declared in headers; collaborators of
generic codec/test helpers are template parameters. No concrete database is
linked here and no `.cpp` is required to use core's definitions.

Every public integer quantity has meaning: `ChangeNumber`, `ListPosition`,
`OperationNumber`, `ModelFormatVersion`, and counts/lengths from base. Model
integer data uses a named `IntegerValue` wrapper. The requirements' raw
`int64_t` arguments are proposed spelling, not an exception to the stated
no-bare-integer rule. Conversions from a host integer occur at a named numeric
codec boundary (not through an implicit conversion), including the Python
binding. Widths used in tests can be reduced through traits; wire widths remain
fixed and overflow is refused before state changes.

## Values, keys and definitions

### Logical representation

`Value` is an owning discriminated union of text, signed 64-bit integer,
binary64 real, `BigInt`, boolean, explicit null, and reference. A reference
contains an optional UUID: null-reference, explicit null and reference-to-nil
UUID are structurally different. Schema validation can reject a reference
whose target does not exist; the codec still represents its exact value.
`UNKNOWN` is a declaration accepting any concrete value, never a stored value
variant. `PropertyType::number` admits integer and real; bigint has its own
declaration and value arm. Native text preserves arbitrary bytes, including
embedded NUL, and float values preserve every bit (ENG-114). No Value
constructor silently normalizes text or NaN payloads. Unicode conversion at
the Python boundary and code-point ordering for non-UTF-8 native text need an
explicit shared policy; valid Unicode text is never silently normalized.

Value identity compares variant then payload. Thus integer 1, real 1.0 and
bigint 1 remain different values, and rewriting one as another is a change.
Float value identity compares payload bits, retaining signed zero and every
NaN payload, so writing a different bit pattern cannot be dropped as an
unchanged write. Query numeric comparison is a separate operation under
QRY-10 of gyldan-query. Core, engine and Python need fixtures that distinguish native value
preservation from language-level numeric equality.

`Key` has no-key, boolean, integer, real and text forms in precisely that
order (CORE-51/54/56). A position and an arbitrary-size integer are the same
integer kind: position 1 and integer 1 name the same entry, while boolean
true, real 1.0 and text "1" remain distinct. Small-integer optimization cannot
change equality, hashing or bytes. Real keys reject NaN, normalize negative
zero to zero and admit infinities. Within kinds, use numeric order, false
before true and text code-point order. Public key inspection returns a large
integer when its content does not fit the small form.

Engine passes bigint's canonical least-significant-first interchange magnitude
directly to key encoding (BIGINT-8, KEY-2), adapting only the named sign type.
Callers do not reverse these bytes. Core record/storage encoding instead uses
BIGINT-13's most-significant-first storage boundary. Physical ordered-key bytes
are derived data and never appear in logical journal records (CORE-63).
A reference retains its explicit optional target; null-reference, explicit
null and a UUID value cannot collapse into the same model arm.

### Definitions and bootstrap

`PropertyDefinition` is an owning logical value: definition UUID, attachment
name, property type, required flag, optional default and optional target
concept. The reference target field has meaning only for reference types.
`own_property_definitions` returns local attachments; `all_property_definitions`
resolves inherited attachments in one read view. Under CORE-80 through CORE-84,
reaching the same definition UUID through several paths yields it once; two
different definition UUIDs under one name are a conflict, even if an own
attachment tries to replace an inherited one. Cycles in concept ancestry are
refused. Changing a definition attachment or parent link checks descendants
that could acquire a name conflict. The engine implements these checks.

Core owns a finite versioned bootstrap manifest: the `concept` and `property`
concepts, their fixed UUIDs, and definitions for `name`, `properties`,
`property_type`, `required`, `default`, `extends` and `target_concept`.
`properties` maps property-name keys to definition references; `extends` names
parent concepts. The proposed resolution of requirement open decision 2 is to require the
attachment key to agree with the definition's `name`; this is not yet a settled
validation rule.
The model has no special create-concept opcode: bootstrap and ordinary concepts
are created by the same logical create/set operations. Bootstrap application
has a narrowly scoped validation mode for the mutually referring initial
concepts, then validates the complete graph before it becomes visible.

Bootstrap numbering is settled by CORE-77 and resolved decision 5: the root
lifecycle operation is unnumbered, followed by an ordinary recorded bootstrap
transaction committing as root change 1. Prepare and validate the complete
builtin graph before the first root request succeeds. The ready root reports
change 1; the first changing user commit takes change 2, and a no-change user
commit returns the unchanged number. Bootstrap failure exposes no ready,
partially initialized root. Recovery/replay uses the recorded create/set
operations and their committed change, not an unjournalled manifest baseline.
Child layers inherit the built-ins without bootstrapping or consuming a local
change. This does not select a new cross-layer history/listing policy.

The fixed UUIDs and complete bootstrap values are already specified by
CORE-92/93 and the requirements' builtin tables. Export those exact fixtures
for engine and Python tests; do not choose another namespace or regenerate
identities from a different naming convention. Python uses the required text
UUID identities; no additional reserved alias mechanism is assumed.

The bootstrap also includes `python_name`, `shape`, `element_type` and
`value_type` exactly as listed in CORE-93. The database stores these ordinary
metadata values but does not evaluate generator semantics. Python consumes
them without installing a second conflicting builtin extension. This adds no
generator dependency to the core runtime. Builtin fixtures supply logical
objects only; the provider records their installation as root change 1 under
CORE-77 rather than assigning numbers inside the manifest helper.

## Handles, views and transaction state

### Read identity and consistent pinning

Each independently written handle is a unit with a stable UUID and its own
increasing change sequence. A change number is meaningful only with its unit;
numbers from different units are never compared to invent a global history.
The stored logical database UUID groups its handles and files. The root
handle UUID may equal that database UUID; equality across these two identity
roles is valid and does not equate runtime instances in copied directories.
Each handle owns a list of direct parent UUIDs fixed at creation: empty for
the root, one entry for a first-build child. Validate same-database ownership,
parent existence and absence of self/indirect ancestry cycles before exposure
on creation or replay. A first-build reader reports a multi-parent handle as
unsupported; it never takes just the first parent. No multi-parent creation
API is introduced. The future feature must define precedence, merge targets
and ancestry capture; existing concept inheritance is unaffected (CORE-144).

The first root request names and creates the root under CORE-20/24 and
ENG-81; subsequent requests use that name and refuse another. Physical database
identity and any precreated files do not imply a model root already named
`main`. A read-only existing database never creates a missing root as a side
effect. The root's ordinary recorded bootstrap is change 1 (CORE-77); the
first successful root request sees that complete committed state.

`version()` returns the complete `Version` of CORE-131/135/137: the handle
UUID and local change for every layer in the captured chain. Python
`get_version()` returns the equivalent value under PYC-34. A scalar local
change alone cannot identify an overlay view because a parent can advance
independently. The direct-parent UUID list describes ancestry, while Version
describes the states read along it. Neither contains segment/generation types.
Session-only query tokens additionally distinguish pending transaction
revisions; they do not turn those revisions into durable historical changes.

`fixed()` is one operation capturing the complete current view. A backend may
implement it with an optimistic double collect: acquire immutable publication
identities down the child's ancestry; COW links retain their recorded parent
view, overlay links sample the current parent; collect the mutable identities
again; accept only if identities and ancestry agree. Publication identities
must be monotone/non-ABA, and descriptor lifetimes must remain valid throughout.
Unchanged double collects identify a common instant between them; mixed
parent/child samples never escape. Retry if anything changed or return the
named replaced/closed-storage error when that applies. This introduces no
reader lock or shared reader registration. It is not a wait-free guarantee
under endlessly changing publishers.

`at(n)` reconstructs the view recorded with this unit's committed change `n`,
including its ancestor vector. A live `fixed()` may therefore have a newer
overlay ancestor at the same local `n` than `at(n)`. The complete token makes
the distinction observable. Past/future numbers are checked in the target
unit; an unavailable change is a named error, never a silently clamped value.
Inside an open transaction the read view is the complete pinned start view
plus that transaction's own writes and creations. Parent commits cannot change
the transaction's meaning halfway through. `fixed()` captures committed state;
it does not expose an open transaction's mutable state to another caller.

Every ordinary live read captures one view at entry. Multi-part reads such as
`reading`, inherited definitions and a query reuse that view. `InstanceCursor`
owns an immutable matching view and yields each matching instance once;
query ordering across layers follows the still-open ordering decision rather
than an invented global creation order. A run inside a transaction captures
its current pending logical delta, including schema and creations, over the
transaction's pinned base. Later mutations, commit or rollback cannot change
the run's membership or captured metadata.

CORE-122/146 require a richer result than a bare UUID. The proposed
`QueryResult` exposes the instance UUID, actual concept UUID and an owning
`QueryMetadata` reference. The cursor owns a finite, deduplicated graph of
concept/definition descriptors: identities, ancestry, property attachments,
typed definition metadata and the schema references needed to construct
instances of the actual returned concepts. Recursive relationships use IDs;
complete metadata is available before a result is exposed. This is logical
model metadata, with no generated language source and no eager gather of every
instance property. The provider can reuse descriptors within a run.

Metadata explicitly distinguishes the captured matching view from the schema
view used for class construction. Python's transaction classes use the starting
committed schema (PY-98), although matching sees staged values. If an actual
concept is absent from that class-schema view, report that fact so PY-86 can
raise its materialization error without another lookup, dropping the match or
substituting an uncommitted class. Both view identities and descriptors come
from the provider result; exact accessors remain proposed.

Python wraps results through the original ObjectHandle's canonical object and
class registries (PY-79/80/81). A query does not create a sibling ObjectHandle
or permanently rebind an existing object to a new snapshot. Later object reads
follow the owning handle's established rules. Cursor membership and metadata
remain captured, with ownership lasting as long as their permitted use; explicit
session close and fork rules still apply. A session-only pending revision token
is not a durable historical change number or reopen token.

### Writers and lifecycle

CORE-10/14 require one writer per target handle, with transactions on
different handles of the same database permitted concurrently. One session
cannot impose a database-wide single-transaction restriction. Starting a
second transaction on the same handle is refused. Copies of the same handle share the same session's open
transaction; a separate fixed view has none. Lock implementation stays outside
core. A refusal is immediate `WriterBusy` with a reason identifying contention.

The observable states are readable/live, transaction-open, readable/closed,
fixed/read-only, rollback-only after a proven noncommitted staging failure,
and stale after commit I/O failure. Begin requires writable live state. Commit
ends a transaction and returns its unit change; a no-op commit returns its
starting local change and publishes nothing. Rollback discards all visible
effects and ends the transaction. A failed mutation has no partial model
effect, so the transaction remains usable unless the backend identifies a
fatal/unknown outcome. An exception from an invalid call does not pretend a
transaction was committed or rolled back.

Root/child creation and close are unnumbered lifecycle transactions. Merge
is a numbered transaction in the destination parent. CORE-27/107 require the
stated active-transaction refusals for close and merge. CORE-21 and resolved
decision 8 also require refusal of both child modes while the parent's
transaction is open, with `StateError(transaction_open)`. Test this before
UUID generation, journal begin, unit-factory calls or storage effects. The
parent's pending edits, pinned version and open transaction remain intact;
no child or child label is consumed. Once the transaction ends, normal child
creation/adoption is an atomic unnumbered lifecycle operation, not another
numbered model change. Repeated close is proposed to be idempotent; its exact refusal/no-op behavior
must match the provider lifecycle contract. Closing a unit is a persistent model event: writes through all values naming
that closed unit are refused while valid historical reads remain available.
Closing a Python storage/session is different: its wrapper invalidates all
handles of that session (PY-9) and may release the underlying storage. It does
not journal a close-unit record. Handles own their implementation lifetime;
destroying the final handle/session releases resources through the concrete
backend. Core does not own file descriptors or a reopen mechanism.

A proven noncommitted staging append I/O failure follows CORE-149, separately
from the commit-failure transition below. Discard the entire affected pending
delta and restore its pinned transaction-start view before returning the error.
Existing live instances and their wrappers resume reads from that base; cached
values and retained collection proxies must agree. Pending-only identities
become nonexistent. Retain the original cause on a rollback-only transaction:
no further mutation is accepted, `in_transaction` remains open, and a second
begin still refuses. A later commit or rollback checks normal session/process
guards first, ends this failed attempt and rethrows its original cause. Consume
the end notification so it cannot poison a later transaction or rethrow forever.

The client keeps the same open storage session, handles and existing instances.
Before a new transaction is accepted, the assembly reopens/replaces the stopped
journal writer under its held-lock, admission and recovery rules. JRN-34's
stopped writer never resumes writing. An unsuccessful recovery raises its own
error rather than exposing a usable writer; a transient staging failure does
not itself require caller close/reopen. The new attempt has a fresh UUID and
uses ordinary change numbering. Preserve independent-unit transactions under
CORE-14. Captured immutable views/cursors still own their previous states.
See [staging I/O recovery](STAGING_IO_RECOVERY.md) for the state transition,
binding notification and provider acceptance requirements.

After commit I/O failure or `CommitOutcomeUnknown`, the whole client storage
session is permanently stale (CORE-13/143). Existing C++ handles and concept
instances retain readable captured state, including their pending edits and
previously unread properties, collections, references and schema. Python
preserves this same provider contract. The raw C++ interface accesses an
instance by its UUID through a handle; no additional object facade is required
to provide these semantics.

The engine retains the captured base plus the owned pending delta, rather
than relying on wrapper caches or unpublished allocation bytes that recovery
may reuse. Retention ownership is established before durability work can fail.
Read leases remain valid through recovery or rebuild in a fresh session;
they are snapshots, not claims about the current or durable database state.
After required cleanup the assembly releases writable capabilities, retaining
only the resources needed by those reads. New handle/fixed-view opening,
in-place reopen, transaction operations and mutations through the failed
session refuse with the proposed StateError reason `stale_after_io_failure`.
Fresh opening creates a separate session and never revives old objects.
Explicit close, destruction and fork rules remain separate. Ordinary non-I/O
refusal follows its normal rollback contract.

No rollback or subsequent successful operation may turn an unknown outcome
into a claimed failure. Concrete implementations settle the result by recovery.
CORE-140 through CORE-142 define a diagnostic
lookup after reopening the same database instance: the error carries the
owning handle UUID and transaction UUID, and `Storage::transaction_outcome`
accepts those two identities. This is one transaction on a branch-like
handle, recorded in that handle's journal, not a second journal transaction.

CORE-145 also gates current reads and transaction starts on backend readiness.
A rebuilding candidate has no public current root or final change number.
The backend exposes it only when complete; unavailable current operations
return its named refusal. A read that already captured a ready immutable view
can finish that operation, and retained stale snapshots keep their explicit
read contract. Core introduces no file lock or filesystem readiness format.

The proposed `TransactionOutcome` has `TransactionStatus` equal to committed,
not_committed or unknown, plus an optional handle-local change number.
Committed lifecycle operations without a numbered change return no number.
No-change transactions are rolled back in the journal and report
not_committed. Missing or partial evidence is not a proof of non-commit;
the owning backend must establish the reported result and preserve I/O
errors. Lookup performs no writes, retries or cross-database search.

A confirmed non-commit leaves the local next change number free. A retry is
a fresh transaction with a fresh UUID and can take that number only if no
intervening change on the handle consumed it. If the first attempt actually
committed, its own UUID continues to identify that outcome. Parent and child
numbering remain independent. The public contract does not promise automatic
replay or constant-time historical outcome lookup.

## Reads, queries, history and merge

Raw `try_get` returns an optional stored value. Missing slots return absence
without exception; explicit null and null-reference are present values.
An unknown instance remains `KeyError(unknown_instance)`. A raw read does not
need a current definition: stored data remains inspectable after a definition
is detached. `get` differs only by raising for an absent slot. `reading` returns
raw optional value, required and optional default from one state; if the needed
definition does not exist its metadata is absent while the raw value remains
readable (ENG-115). The Python object
layer applies defaults/required policy, so native and reference stores agree
without silently materializing defaults. Writes validate current definitions.

A property read never gathers all properties of an instance (CORE-19).
`reading` gives the requested stored value and available definition metadata
from one state; when the property is no longer defined, metadata is absent
and the raw value remains readable (CORE-7/96 and ENG-115). Unknown instances
and invalid concept use retain their named errors. `required` and `default`
are metadata, never automatic store validation/materialization (CORE-8).

### Python boundary integration

Use existing core operations before proposing another public seam.
`create_instance` already accepts initial values atomically (CORE-91), and
core-py's definition/attachment helpers map to a fixed small number of
ordinary model calls. Failed compound creation leaves prior transaction state
unchanged; it may consume an external UUID-source draw but returns no new ID.
These operations produce ordinary records, not new schema opcodes.

The object layer's required query and keyed-property capabilities need the
provider calls listed in core-py's additions; exact new signatures must be
coordinated at that boundary. A bulk `entries` call or combined scalar value/schema read remains a
separate proposal. Query/list result metadata is now required by CORE-146;
that requirement does not automatically expand scalar getter APIs. Before adopting it, demonstrate that the supported
operations cannot meet PY-23/24 and same-view semantics. Cold reference-class
resolution and cache-version validation are explicit feasibility checks:
a value/default read alone carries neither a target's complete schema nor
its captured Version. No design may claim the required call count is met
without accounting for those additional reads.

Queries directly use one Query-owned immutable condition tree over one view.
Core exposes the configured Query types, rather than copying their enums or
constructing a second tree. Query supplies a value/key-trait configuration so
the same AST implementation can hold Core values and keys without including
Core headers; exact template spelling remains proposed. Core retains ownership
of model Value/Key identity and schema types. The current fixed Query value
subset is not sufficient for this binding: bigint, explicit null, null/real
references, keyed looks and safe stored-NaN handling must be supported before
full integration is claimed. Query evaluation may read slots through a supplied
reader; a per-candidate owning Record map is not required.

Queries evaluate that tree over one captured view. The candidate
sequence includes instances of descendant concepts and pending creations,
deduplicated by UUID, with pending creations after committed instances
(CORE-121). Ordering across layers and the relation to query order remain
requirement open decision 10; no global cross-handle creation counter is assumed.
What the tree means (looks, empty `all_of` and `any_of`, negation, absent
values, numbers by value and ranges) is defined and designed in
[gyldan-query](../../gyldan-query/dev-docs/DESIGN.md) (QRY-10 to QRY-15). The engine evaluates
it with gyldan-query: by a scan in the first build, and through an index when
it has one, which changes the cost and never the answer (QRY-20). Explicit
null exists, and queries use stored values, not implicit defaults (QRY-11).

The revised Python query builder lowers to this existing algebra, without a
Python predicate callback or object-layer filtering:

| Python construction | Core condition tree |
| --- | --- |
| `term == value`, `term.is_in(values)` | equals, one_of on the term's Look |
| `term != value` | negation of equals; by this proposed rule an absent slot matches inequality |
| `<`, `<=`, `>`, `>=`, `between` | in_range with the corresponding exclusive/inclusive bounds; `between` includes both endpoints |
| `exists()`, `missing()` | exists and its negation |
| `contains(value)` | any_entry + equals |
| `has_key(key)` | entry(key) + exists |
| `term[key]` | replace Look with entry(key) for the following test |
| `&`, `|`, `~` | all_of, any_of, negation |

A reference range is invalid. Python validates property names, operand types,
reference ranges, generated-class identity and view provenance while building
the tree, using the class's captured schema metadata and no store reads
(PY-38). The Query-owned immutable condition constructors exposed by Core
validate structural shape, including
CORE-49's immediate ValueError for entry(Key::none());
engine additionally checks schema-dependent validity when executing a tree
received directly through C++ or decoded from another caller. Neither layer
silently widens an invalid type. These checks serve different callers and do
not authorize delaying Python builder errors until iteration.

A Python Query is reusable and starts a new run on each iteration or `first()`.
Only at run start does it call core `find`; a condition-free query calls
`instances_of`, with the same result-view rule. Inside a transaction the object
layer first flushes its pending object edits through ordinary mutation calls,
then starts the store query (PY-40). A failed flush starts no query. The core
cursor captures the now-current transaction revision, so conditions, result
membership and result metadata see that run's captured state. Returned
Python objects retain their original ObjectHandle identity and subsequent-read
semantics rather than being permanently rebound by iteration.
`first()` consumes at most the first result but uses exactly this path.

Numeric query comparison across int, bigint and real, exact and without
rounding (QRY-10), is gyldan-query's, as are the rules for NaN, booleans and
ranges of one type (QRY-13). It differs deliberately from Value identity
(below), and core's conformance vectors check that every provider keeps it.

History uses the required `LayerChange { handle UUID, ChangeNumber }` and
complete `Version` values (CORE-30 through CORE-37, CORE-138). `last_change`
returns the named change; `change_before` may return no earlier change. Asking
for a still-uncommitted new instance's last change is a key error, not a
fabricated number. Fixed views exclude later history, and scalar `at` refers
only to the target handle's own layer. Reject an absent local change, an
incorrect ancestry list or a nonexistent ancestor change (CORE-31/33).
A fixed handle cannot advance beyond its captured local change.

The model does not compare raw change numbers across handles. CORE-147/148
and resolved decision 1 distinguish receiver-local transaction navigation from
item history in the effective captured view. The latter uses all intervening
recorded transaction views and ancestor bases, preserving applicable local
overrides at ancestor-sourced entries. An owned HistorySnapshot supplies the
mixed state directly; it does not fabricate a child Handle.at or require the
child to have existed at the ancestor's source change. Overlays and COW apply
their respective ancestor cutoffs. Pending, ineffective and masked writes are
excluded. Cursor boundaries preserve position; retained entries own their
snapshot resources independently of the cursor. See [history API](HISTORY_API.md).
Open decision 11 still governs additional validity constraints on arbitrary
caller-supplied Versions; this history API does not resolve that separate rule.

A merge is one parent transaction while the backend holds child and parent
locks in a stable UUID order. It captures both complete read views. Full merge
includes child additions, updates and tombstones; selected merge includes the
named slots and the identity/schema/reference dependencies needed to represent
them. The proposed resolution of merge validation/schema-carry open decisions
is to validate the resolved destination graph before publication; exact policy
remains with core requirements decisions 3 and 4. A merge may
create an instance under the same UUID in the parent when only the child could
see it; it must not treat every merge as property sets. **Proposed conflict
policy:** selected child state overwrites the corresponding parent state;
missing/incompatible dependencies fail the whole merge rather than partially
copying. CORE-105 distinguishes required materialization: an owner created
for selected values receives only those selected properties; required concepts,
definitions and referenced instances receive every property the child wrote.
A selected absent value creates no instance. Core's final payload contains the explicit resolved creates/sets/
removes and parent creation order. Replay never rereads a now-changed child to
decide effects. A merge with no effects obeys the no-op commit rule. CORE-107 refuses a merge from a closed child, into a closed parent, from
a root/fixed handle, or while either participating handle has an open
transaction. Readability of a closed child does not grant merge permission.

### Store properties and operation guards

Store properties are definition-free values local to one handle, with the same
key forms and per-slot history as instance values (CORE-110 through CORE-113).
They neither inherit nor merge. A transaction containing only a store-property
change still takes a local change number. Reading before the first write
raises KeyError (CORE-111), and a fixed view retains its historical value.

A read-only database refuses changes before acquiring a writer lock (CORE-18).
Fixed/closed handles refuse the operations specified in CORE-27/32. Copies of
a handle share state; explicit wrapper session close is a separate event.
The concrete owner checks process identity before every call through a storage,
handle or transaction; a post-fork child refuses all such access, including
reads, until a separate open (CORE-139). Core owns the semantic refusal and
conformance cases, not OS process detection. Concurrent-call guarantees beyond
required fixed-view reads remain requirement open decision 7.

## Logical records and deterministic bytes

Core serializes logical model records; journal owns framing, checksums, file
identity and durable append. The codec must not depend on journal limits or
carry file offsets, encoded keys, segment locations or allocation choices.

CORE-75 requires one `taut` schema for records and commits, with generated
C++ types and deterministic CBOR bytes. CORE-62 stores the encoding version
once beside the record stream; individual records do not repeat it. Choice
arms identify record, value and key kinds without an independent ad hoc type
tag. Schema generation and encoding remain core-owned; Python never uses
the schema directly. The generated path must be exercised with the supported
external tool before freezing bindings or proposing dependency changes.

| Schema choice | Required logical content |
| --- | --- |
| root | Root handle UUID, empty direct-parent list and name. |
| child | Direct-parent UUID list (one entry), child UUID, mode and parent creation Version. |
| close | Handle UUID. |
| begin | Handle UUID and complete transaction-start Version. |
| create | Instance UUID and concept UUID. |
| set | Instance UUID, property name, key and value. |
| remove | Instance UUID, property name and key. |
| set_store | Property name, key and value. |
| merge | Source and destination handles, child Version and destination Version, followed by the resolved ordinary effect records. |
| commit | Optional handle-local change number, position of an unnumbered lifecycle operation among numbered changes (CORE-65), and every CORE-61 replay decision, including ineffective writes. |

The transaction identity is assigned once and passed to the journal boundary
as required by CORE-74; this logical table does not duplicate framing fields
inside every record. Root, child and close commit without consuming a change
number. Their commit metadata still records where each falls among the
numbered changes; child creation records its parent creation Version.
Bootstrap is a separate ordinary transaction after the root record, committing
as root change 1; it is not an unjournalled change-0 baseline.
A merge has no begin record. Record accepted mutation calls as they occur
(CORE-68); later rollback leaves those records unapplied. A no-change
transaction ends as journal rollback and returns the unchanged local number.
Commit metadata supplies the final no-op decisions so replay does not compare
values to choose effects. Replay consumes recorded UUIDs and complete Versions
rather than drawing new identities or re-reading current parent state.

Schema choice arms preserve integer/float/bigint, boolean, explicit null and
reference distinctions (CORE-76). A null reference is the reference arm without
a target. The schema must preserve arbitrary native text bytes and float
payload bits under ENG-114. A proposed supported-tool fixture uses byte-string
payloads inside logical text and float-bit choice arms, retaining deterministic
CBOR without irreversible normalization. This route needs a taut generation
and golden-vector check before its exact schema is fixed.
Bigint magnitude uses `stored_magnitude()` and
`from_stored_magnitude()` from BIGINT-13: most-significant byte first, empty
nonnegative zero and no redundant leading bytes. Core validates the incoming
canonical form before calling a normalizing factory, so padding or negative
zero cannot be silently accepted as canonical. UUIDs, lengths and logical
payloads use the schema's deterministic CBOR representation, not a second
fixed-width record format. Exact schema tags and generated fixtures remain
implementation artifacts checked by golden vectors against CORE-69/75/76.

`DecodeLimits` names the caller's maximum record bytes, string bytes, element
count and nesting depth. Check all lengths, sums and offsets before allocation;
no truncated buffer or hostile count can cause unchecked arithmetic or an
unbounded allocation. Successful decoding returns fully owned values or a
separately named borrowed view tied to its input lifetime—never a hidden span
inside an owning-looking `Record`. Initially implement owned decode only.
Malformed bytes raise `base::Damaged` with CORE-69's exact reasons:
`cut_short`, `unknown_kind`, `invalid_value`, `not_canonical`, `missing` or
`trailing_bytes`. Allocation
failure remains a resource error, not a false corruption diagnosis.

Each logical record occupies one journal frame under JRN-39; a too-large record
is refused rather than fragmented. A transaction may contain many record
frames, all belonging to that one attempt. Exact frame limits and durable
marks belong to the journal contract, not fields added to model records.

## Errors and lifetime contracts

Core's three model categories are missing requested entity (`KeyError`),
unacceptable input (`ValueError`) and invalid operation state (`StateError`).
Each carries a stable enum reason and structured identities where useful;
messages are diagnostics, not machine-readable reason codes. WriterBusy and
CommitOutcomeUnknown are named StateError subtypes in the proposed hierarchy,
preserving catchable names without inventing a fourth model category.
Byte corruption is base::Damaged, shared with lower layers. Resource failure
and concrete opening/refusal errors retain their distinct owners and are mapped
by Python to its named contract classes.

Representative reasons include unknown instance/concept/property/change,
missing value, invalid key, type mismatch, inheritance cycle, conflicting
definition, wrong reference target, counter exhausted, no transaction,
transaction already open, fixed handle, closed unit, read-only session,
stale_after_io_failure and writer busy. Pinning, checking and
result state use named enums rather than magic values. Successful absent-value
reads build no exception or error text.

## Validation and requirement coverage

Core unit tests run without any concrete database. They cover variant
normalization/equality/hash, integer boundaries, signed zero/NaN/infinities,
exact mixed numeric comparison, builtin manifest consistency, condition shape,
all record round trips, canonical golden vectors and rejection at every byte
truncation/length boundary. Decoder fuzz inputs use explicit budgets. Compile
checks reject integer-quantity mixups and accidental dependencies on storage.

The reusable conformance suite accepts a factory with construction, fresh
session, fixed view and fault hooks. It defines no implementation. Engine,
memory and shared run the same suite; core-py owns the corresponding Python
suite. A small readable test model is test-only, storing immutable snapshots
and explicit event lists. Random commands include schema creation, values of
all kinds, both child modes, nested views, no-ops, removals, rollback, history,
queries and merges. Check results and named errors after every step and record
seed plus reduced command trace. Independent model code must not call engine
helpers or use the production record application algorithm.

| Requirement | Design coverage | Acceptance check |
| --- | --- | --- |
| CORE-1, CORE-2 | Modules/public form; abstract handles | A client translation unit uses only core/query and their declared dependencies; two concrete backends run identical client code. |
| CORE-3 | Values/definitions; logical records | UUID/name addressing across normal calls, bootstrap aliases and replay. |
| CORE-4, CORE-5 | Read identity and consistent pinning | Concurrent parent/child commits cannot create a mixed fixed view; old fixed values survive later commits; live calls advance. |
| CORE-6, CORE-7 | Raw value and property metadata | Distinguish absence/null/null-reference and definition presence; requested value and available required/default metadata come from one state. Query schema packaging is covered separately by CORE-146. |
| CORE-10 | Writers | Second writer in one unit refuses immediately; independent-unit writers can progress. |
| CORE-11, CORE-12 | Commit and rollback | No-op returns prior number; rollback leaves no committed effects. CORE-91 initial creation is atomic; optional define/attach helper changes cannot be inferred from these requirements. |
| CORE-13, CORE-143 | Permanently stale readable state | Inject commit I/O failure and unknown outcome; C++ instance reads retain base plus pending edits, including unread properties/references/schema. Every new handle, transaction and mutation refuses by name. Fresh-session recovery and later allocation leave retained reads unchanged and never revive old objects. Python tests exercise the same provider guarantee. |
| CORE-149 | Staging failure rollback and same-session retry | Inject a proven noncommitted staging append failure after accepted edits. Live C++/Python instances and collection proxies restore the pinned base, pending creations disappear, end reports the original failure once, and a new transaction succeeds through the same session/handles after internal writer replacement. Captured views, other units and unknown commit outcomes keep their separate contracts. |
| CORE-140, CORE-141, CORE-142 | Per-handle outcome lookup | Error carries handle/transaction UUIDs; distinguish committed local change, known non-commit and unknown. Retry uses a fresh UUID and reuses a number only if still available; lookup never confuses it with the first attempt or an ancestor change. |
| CORE-20, CORE-21 | Handles; root/child records | Root lookup, both child modes, child enumeration, identity stability and replay; open-parent child refusal by name before effects, preserving pending writes. |
| CORE-144 | Logical database and direct ancestry | Empty root/singleton child parent lists round-trip in records; root UUID may equal database UUID; reject foreign/missing parents, self/indirect cycles and unsupported multi-parent operations. Keep full Version and concept inheritance separate. |
| CORE-145 | Backend readiness | Current reads and begin refuse during rebuild; no candidate root or intermediate change number escapes. Already captured views finish and retained stale views remain readable; current state becomes available only at complete publication. |
| CORE-146 | Provider-owned query results | Cold derived concept instances materialize without identification/schema calls; descriptors are complete, owned and deduplicated. Separate matching/class-schema views, uncommitted-class status and original ObjectHandle identity follow the required rules. |
| CORE-22 | Merge | Selected/full merge produces one parent change; includes creations/tombstones; any failure leaves parent unchanged. |
| CORE-23 | Lifecycle | Close blocks all writes but retains fixed and historical reads; storage close is tested separately by wrapper. |
| CORE-30 | History/view coordinates | Earlier state, previous and last touch, and selected-property histories agree with a small model; no cross-unit scalar comparison. |
| CORE-40 | Query candidates | Descendant concepts, deduplication, creation order and pending creations; condition-free Python query uses the same listing. |
| CORE-41, CORE-42 | Query expression and view | Every leaf/look/boolean operator against a pinned view, keeping gyldan-query's meaning (QRY-10 to QRY-15); PY-37 through PY-41 lowering/flush/start-view semantics. |
| CORE-50 | Values/keys | Variant distinctions including number integer/real/bigint and positional/boolean keys. |
| CORE-51, CORE-52 | Keys | Small/large representation boundary yields one integer key; both zero signs share one real key; NaN refused. |
| CORE-53 | Errors | Every invalid operation has category+reason; absence path avoids exception construction. |
| CORE-60 | Record schema | Every kind has fixtures and round-trip tests including root/child/close/store/merge. |
| CORE-61 | Commit body, explicit replay inputs | Replay after changed UUID source and unrelated hash seeds preserves identities, order and state; engine additionally compares allocated bytes. |
| CORE-62, CORE-63 | Codec and ownership | Golden bytes independent of host; no stored pointer/encoded-key/file-offset member in record schema. |
| CORE-70, CORE-71 | Reusable suite and model | Same suite runs on engine's test binding, native memory and shared backends; long seeded differential runs. |


| CORE-8, CORE-9, CORE-19 | Raw/metadata read boundary | Defaults/required never materialize or reject core writes; unknown instance differs from absent slot; no all-instance gather. |
| CORE-14, CORE-15, CORE-16, CORE-17, CORE-18, CORE-139 | Transactions, guards, external numbering | Concurrent handles transact independently; each transaction pins its base; invalid state/read-only/fork calls refuse by name; numeric conversion is explicit. |
| CORE-24, CORE-25, CORE-26, CORE-28, CORE-29 | Root naming, child modes and identity | First root request names it; repeat wrong name refuses; labels/UUIDs reopen; overlay and COW visibility, copied-instance distinction and handle equality agree. |
| CORE-31, CORE-32, CORE-33, CORE-34, CORE-35, CORE-36, CORE-37 | History and fixed views | Exact ancestry/version validation, precreation absence, uncommitted-instance last-change refusal and within-layer ordered unique effects; captured item order and mixed-state reconstruction follow CORE-147/148. |
| CORE-47, CORE-48, CORE-49, CORE-120, CORE-121, CORE-122 | Conditions and cursor capture | Reject invalid nested leaves before scanning; immutable result membership; pending instances last; inspectable value AST and UUID results. Conformance runs of QRY-10 to QRY-13 (moved from CORE-43 to CORE-46) through a handle: exact numbers, absent/default distinctions, empty conjunction/disjunction, valid ranges. |
| CORE-54, CORE-55, CORE-56, CORE-57, CORE-58, CORE-59 | Keys, lists and value identity | Required key order and position/integer identity, exact typed values, no stored list length, history by position, empty-name and missing-removal errors. |
| CORE-64, CORE-65, CORE-66, CORE-67, CORE-68, CORE-69, CORE-74, CORE-75, CORE-76, CORE-77, CORE-78 | Logical records and generated codec | Required lifecycle fields/list ancestry, unnumbered lifecycle, merge without begin, UUID identity, accepted-call records, exact damage reasons, schema-owned canonical CBOR, external format version, MSF bigint, bootstrap sequence and no-change rollback. |
| CORE-72 | Reopen conformance | Same visible values, definitions, queries, history and named refusals after reopen; backend factories supply fresh/existing instances. |
| CORE-80, CORE-81, CORE-82, CORE-83, CORE-84, CORE-85, CORE-86, CORE-87, CORE-88 | Schema data and validation | Multiple concept parents, keyed links, cycle/name conflicts, historical ancestry, unique names, definition type/default rules and unknown-without-default behavior. |
| CORE-89, CORE-90, CORE-91, CORE-95, CORE-96, CORE-97, CORE-98 | Instance/property operations | Reference visibility/null and valid target cases; named/initial creation atomicity; concept checks; detached raw values still readable; current write validation. Target enforcement ambiguity is retained as open decision 12. |
| CORE-92, CORE-93, CORE-94 | Bootstrap/type fixtures | Exact UUIDs and listed builtin metadata before caller transactions; property type names round-trip and reject unknown names. |
| CORE-100, CORE-101, CORE-102, CORE-103, CORE-104, CORE-105, CORE-106, CORE-107, CORE-108, CORE-109 | Merge closure and lifecycle | Selected current child values, full local changes, no-op, removals, precisely necessary creations, overwrite, all closed/fixed/active refusals and own-parent destination. Creation-order policy remains tied to open decision 10. |
| CORE-110, CORE-111, CORE-112, CORE-113 | Local store properties | Numbered commits/history/keyed values without definitions; neither inherited nor merged. |
| CORE-130, CORE-131, CORE-132, CORE-133, CORE-134, CORE-135, CORE-136, CORE-137, CORE-138 | Version and change coordinates | Independent local counters, captured complete ancestry, recorded bases, fixed historic parent states, per-layer lookup, base monotonicity, destination merge number and exact Version/LayerChange identity. |

Query integration checks explicitly start a run after flushing object edits,
mutate/commit/roll back the source transaction while the cursor is held, and
verify membership and result metadata stay at run start while canonical
objects retain their owning handle's established read and identity rules.
Core-py/Python additionally count zero store calls during each invalid condition
construction, prove no object-layer filtering occurs, and compare every PY-37
operator on native memory, shared files and the pure Python reference. These
are planned implementation checks, not results obtained in this design task.

Boundary tests account for all calls needed to resolve an uncached reference
class and validate a cached object's view. Extra batch helpers cannot be
required merely by appearing in a design proposal. Atomic initial creation
fault tests compare complete prior staged state and verify that accepted
records replay identically after rollback or commit. Coverage of still-open
cross-layer/schema policies remains conditional until their owning decisions.

C++ examples and implementation follow the stated coding standards: braced
control bodies, traits-supplied collaborators, semantic quantities and no
preprocessor conditional sections. The implementation pipeline should run the
workspace's planned syntax-aware source checks over all headers and selected
platform source alternatives, including disabled branches, without pretending
that every target was compiled here.

## Implementation sequence and completion

1. Agree typed scalar/base/bigint seams; implement logical values, keys, errors
   and exact comparison helpers with unit/golden tests.
2. Export the specified builtin UUIDs/manifest and align Version and proposed
   history ordering with engine/core-py. Export logical fixtures usable by both languages; do
   not make pure Python import C++ to obtain them.
3. Implement handle/storage/cursor abstractions and the conformance factory
   contract. An interface-only package must build independently.
4. Define the required taut schema and generate its C++ types/codec; verify
   deterministic CBOR, bounded decoding, canonical vectors and malformed-input
   tests with the supported tool. Send records to engine/journal adapter
   review before a durable database is written.
5. Implement reusable semantic and differential suites. Concrete repositories
   supply factories and run them; core must not acquire a production dependency
   on those repositories to exercise its tests.
6. Verify API mappings with core-py and Python: no lossy integers, mixed-view
   defaults, untyped key collisions, missing fixed-view operation or plain
   runtime-error escape.

Completion means the public core package has only its declared dependencies
and verified schema-tool integration,
its own unit/codec checks pass, every first-build requirement has a conformance
case, and the concrete repositories execute those suites. Writing this design
does not claim any of those runtime checks have already passed.

## Design rationale, decisions and limits

A merge must journal newly visible creations, including an instance whose
UUID already exists in another layer: property writes alone do not identify
which instances become visible or their creation order. Tombstones preserve
removals. Unchanged writes cannot be decided at mutation time because a
transaction may set a value and later restore it. The final commit therefore
carries the precise effective/dropped operation decision. Last/previous APIs
use a per-instance history index so they need not scan every property history.

Python's ordinary equality treats 1 and 1.0 as equal, while CORE-50 requires
their Value kinds to remain distinct. Canonical tagged equality must cross
the language boundary unchanged. Keys, inheritance inspection, instance
enumeration, condition trees and transaction-state calls must be explicitly
mapped in core-py to support the object layer without private native methods.

Individually consistent reads can combine values from different publications
when several calls form one logical read. Pinning the whole ancestor chain
provides one complete view; a child's local number alone cannot identify
concurrent parent changes. The double-collect algorithm and record format
require the targeted concurrency, codec and differential tests specified above.
See the workspace [design rationale](../../dev-docs/DESIGN_RATIONALE.md) for
related cross-component reasoning.

Remaining handshakes include provider history/reopening integration,
float-value identity, ambiguous merge/schema policies
listed in the requirements, and the generated taut integration. Builtin UUIDs,
bootstrap metadata, numeric query comparison and record encoding semantics are
already specified and must not be reopened as arbitrary design choices. Owners are core with engine/core-py/Python
as appropriate; root coordination tracks them. They are bounded API/fixture
decisions, not permission to change dependencies. PYC-6's “any size wherever
an integer is” must be reconciled with NUMBER's specified int64 arm: the
proposed lossless route chooses BIGINT for a wide raw Python int and rejects
an explicitly NUMBER-tagged out-of-range integer, never truncates it.

Scan queries suffice for the first alpha. Query indexes and optional
per-concept instance indexes are a near-term post-alpha priority, expected
before production release with exact release criteria still to be set. The
query/result contract must remain stable. Required ordered slot/history
structures are unaffected. Migrations, reclamation, binary compatibility with
other formats and new languages remain outside this first build. No external
dependency defect or infrastructure change has been demonstrated necessary
by this design work.
