# gyldan-core-py design

Status: 17 November 2026. The first Python contract and conformance package
is implemented; see [implementation notes](IMPLEMENTATION.md). This design
includes the promoted catalogue, explicit history and multiple-parent contract;
native-provider acceptance remains separate from the pure Python implementation.

## Current object API addendum

The authorized object-layer implementation promotes PYC-43/PYC-44. The exact
public calls and the resolution of the scalar/cache/reference seams are in
[OBJECT_LAYER_API.md](OBJECT_LAYER_API.md). That addendum supersedes this design's
earlier statements that keys, removal, membership, state, combined reading,
snapshots and description accessors are still waiting for a public interface.
The follow-up [catalogue and history addendum](CATALOG_AND_HISTORY_API.md)
settles folder calls, per-layer history, ordered parents, derived lookup and
the random Query extension. It supersedes the earlier deferrals below. Native
filesystem implementation and provider acceptance remain separate.

## Responsibility, scope and authority

This repository owns the pure Python model interfaces, value types, errors and
reusable conformance suite. It contains no store, native binding, journal
codec, file implementation, schema generator or object cache. The package is
`gyldan-core-py`, its only import root is `gyldan_core`, and its runtime needs
Python 3.12 or later and the standard library only. `pytest` is a test dependency,
not a runtime import (PYC-1, PYC-2, PYC-12, PYC-13).

[Requirements](REQUIREMENTS.md) are authoritative. The [shared brief](../../dev-docs/DESIGN_BRIEF.md)
and [dependency contracts](../../dev-docs/DEPENDENCY_CONTRACTS.md) coordinate
repositories; proposals there do not override a current requirement or close
an expressly open decision. This reconciliation changes the design and the
newly authorized query requirements; it changes no source or dependencies.
[gyldan-core](../../gyldan-core/dev-docs/REQUIREMENTS.md) is a semantic reference,
not an import or build dependency. [gyldan-test-py](../../gyldan-test-py/dev-docs/REQUIREMENTS.md)
and [gyldan-python](../../gyldan-python/dev-docs/REQUIREMENTS.md) implement and
consume the interface. Changes in those repositories require their own scope.

Preserve the published names `StorageIf`, `HandleEnum`, `AllKeysEnum`,
`ConceptInstance`, `ConceptBuilder`, `PropertyKey`, `PropertyValue`, `Version`
and `LayerChange`. `HandleId` remains present while its retention is undecided.
Preserve existing names; PYC-43 explicitly authorizes the added abstract
methods for the object layer, rather than inferring them from a design sketch. PYC-37's outcome lookup and
PYC-42's query/list/condition/result support are required now, with exact
spellings implemented. The catalogue/history addendum supplies the additional
current calls without adding runtime dependencies.

## Package organization

The following module split is an implementation proposal within this repository:

| Module | Responsibility |
| --- | --- |
| `gyldan_core.__init__` | Deliberate public re-exports without backend discovery. |
| `gyldan_core.values` | Existing enums, immutable value/key selectors, Version, LayerChange and outcome values. |
| `gyldan_core.errors` | The six shared error classes and their named reasons. |
| `gyldan_core.interfaces` | Existing storage, handle, instance and builder ABCs, with semantic docstrings. |
| `gyldan_core.conformance` | Pytest cases, provider fixtures and an independent test oracle. |
| Condition/opening modules | Proposed home for the additional public calls/data shapes required by Python; agree their signatures before adding ABC methods. |

The ABCs state behavior. They do not implement transactions, query evaluation,
inheritance resolution or storage. Pure value validation is appropriate here.
The conformance package is not imported by the runtime root.

## Values, identifiers and keys

Instance identities are UUID text, including the fixed built-in concept IDs
listed in the requirements. Mirror core's exact UUID fixture: `concept` and
`property` are their concept names, not alternate identity encodings. No
`__concept__` or `__property__` identity aliases are introduced. A handle's
`get_id()` returns its label; handle UUIDs in `Version`, `LayerChange` and
outcome errors have a different role. A future direct UUID accessor remains
an explicit deferred choice (PYC-4, PYC-18).

`PropertyValue` is frozen and carries a concrete `PropertyType` and one scalar
payload. The public fields keep their current names and order. `UNKNOWN` is a
property declaration, never a stored value; lists and maps are keyed properties,
not arbitrary payloads (PYC-5, PYC-19, PYC-20).

| Property type | Accepted payload and returned form |
| --- | --- |
| `STRING` | Python `str`. |
| `BYTES` | Immutable Python `bytes`, including an empty sequence and all byte values. |
| `NUMBER` | An `int` within signed 64-bit range or a `float`, preserving which; never `bool`. |
| `BIGINT` | An `int` of any size, including small values; never `bool`. |
| `BOOLEAN` | `bool`. |
| `NULL` | `None`, as an explicit null value. |
| `CONCEPT_INSTANCE` | Visible instance UUID text or `None` for a null reference. |
| `UNKNOWN` | Refused as the type of a value. |

Python integer conversion must inspect the complete value before choosing a
native representation. PYC-6 permits arbitrary integers in the positions that
accept them; it does not erase PYC-20's explicit `NUMBER` bound. An explicitly
`NUMBER`-typed wide integer is refused as `NotAcceptable`, consistent with
PY-61, never truncated or silently retagged. Inferred object-layer typing is
owned by gyldan-python, including PY-93.

Value equality and hashing include the property type and scalar alternative,
not Python's default mixed numeric equality (PYC-17). Integer 1, real 1.0,
bigint 1 and boolean true remain different values. Explicit null and null
reference differ. Float conversions preserve their bits, including signed zero
and NaN payloads; equality/hash fixtures must agree with core's type/content
semantics. No Python-side NaN normalization is allowed to change stored data.
Hashes are process-local implementation details, not stored identifiers.

`Key` remains the public union `int | str | bool | float | None`. Classify bool
before int. A list position and an integer key are the same integer kind at
all magnitudes: position 2 and integer key 2 name one entry. The normalized
internal discriminator used for equality or hashing is private, not a new
public `Key.position`/`Key.integer` API. Float keys normalize negative zero to
zero and refuse NaN. Other Python key forms are `NotAcceptable` (PYC-16).

Key order follows CORE-54: no key, boolean, integer, float, text; false precedes
true, integers order by value at every size, and text orders by code point.
Thus 1, 1.0, true and "1" are four entries. `PropertyKey` equality/hash include
record ID, property name, and the key's kind and value; its
`property_instance_id` field is an entry key, not another instance identity.
Do not use a plain Python dict keyed by the raw mixed numeric keys as the
semantic oracle without preserving their kinds.

A missing result is distinct from `PropertyValue(None, PropertyType.NULL)` or
a null reference. In a proposed nonthrowing read, an outer `None` may represent
absence while a present null remains a `PropertyValue`.

Property-name inputs that are not encodable text are refused as
`NotAcceptable` under PYC-30. Model text is not implicitly case-folded or Unicode
normalized. The exact conversion policy between Python `str` and native
arbitrary-byte text remains a boundary question described below; it must not
be resolved by restricting native values. Filesystem path conversion is a
separate provider responsibility.

## Existing operations and core mappings

The complete call mapping in the [interface](REQUIREMENTS.md#interface) remains
the baseline. The following table records how it is implemented without
inventing compound core methods (PYC-3):

| Python call or group | Core meaning and checks |
| --- | --- |
| `StorageIf.get_handle` | `Storage::get_handle`. The first root request names the database's sole root; another name is refused (CORE-24). No factory-imposed `main` name. |
| `StorageIf.transaction_outcome` | `Storage::transaction_outcome` with handle and transaction UUIDs; preserve status and optional local change number. |
| `Handle.get_id`, `get_version`, `close` | `label`, `version`, `close`, respectively. |
| `get_instance` | `concept_of` checks visibility; return an instance bound to the requested handle. |
| `get_concept` | `find_concept`. |
| `get_concept_instance` | `find_concept` plus `concept_of`, compared; exact by default; `include_derived=True` checks ancestry. |
| `instances_of`, `find`, QueryCursor | Provider list/query with bound ConceptInstance results and carried actual-concept/query-view/schema metadata; no follow-up identification or schema reads (PYC-42). |
| `get_store_property`, handle `get_keyed_property` | `try_get_store`, with no key or the supplied key; absence raises `NotThere`. |
| `set_store_property` | `set_store` with no key. `set_keyed_store_property` supplies the keyed form. |
| `start_transaction`, `commit`, `rollback` | The corresponding core calls; transaction start returns the same handle object. |
| `at`, `record_at` | Core `at` accepts a Version or handle-local change; `record_at` obtains the instance through that fixed handle. |
| `last_change_number`, `previous` | `last_change` returns LayerChange; previous combines last-change, change-before and the selected historical view. The caller selects one layer explicitly; no cross-layer ordering is invented. |
| `iterator` | Yield this handle, then its descendants depth-first in child creation order. This is not a history iterator. |
| `iterator_for` | `changes_touching`, then the appropriate fixed handle for each change; each layer's numbers ascend. An explicit `layer_uuid` selects its fixed handles and recorded bases. |
| `create_handle` | Core child creation with the supplied COW/overlay mode. |
| `merge`, `merge_to_parent` | `merge_all_to_parent`, or `merge_to_parent`; `AllKeysEnum.ALL` selects the former. Return the parent's local number. |
| Instance `get_handle`, `get_instance_id` | The existing bound handle and the UUID by which the instance was obtained. |
| `get_concept_id`, `get_concept_name` | `concept_of` and `concept_name`. |
| `get_property_definitions`, `get_property_definition` | `all_property_definitions` and `property_definition`; include inherited definitions. Missing definition raises `NotAcceptable`. |
| `define_property` | Create a property instance with metadata then attach it; or revise the concept's own definition with ordinary set/remove calls. |
| `use_property` | Check concept kind and required metadata, then set the concept's property entry under the definition's name. |
| `create_instance` | Core create-instance with no name or initial values. |
| `get_concept_builder`, builder `build` | Accumulate local inputs; one core create-instance call with name and initial values at build. |
| Instance `get_property` | One core `reading`, then PYC-14's missing-value rule. |
| `get_keyed_property` | Core `get` for an actual key; `None` follows `get_property`. |
| `set_property`, `set_keyed_property` | Core `set` with no key or the supplied key. |
| `remove_property` | Core `remove` of the single-valued entry; not an implicit removal of every keyed entry. |

Single-value reads apply the definition only when no stored value exists:
missing definition or required property raises `NotAcceptable`, even when a
required property has a default; otherwise return its default or raise
`NotThere`. A missing keyed entry always raises `NotThere` (PYC-14, PYC-15).
Value, required flag and default are taken from one `PropertyReading`, not
separate calls. An explicit null default differs from no default and is read
at the view's version (PYC-25).

`define_property` validates its name, property type, exact boolean required
flag and default before any mutation. It inspects own definitions for revision,
not inherited ones. Revision preserves the definition UUID and shared users,
removes the old default before changing type, then writes the new fields and
optional default. The number of core writes is fixed by those metadata fields,
not by the number of concept instances. `use_property` validates that its
argument is a definition with name/type/required before attaching it. Neither
helper commits (PYC-21, PYC-22, PYC-24).

A builder belongs to the concept from which it was obtained and holds the
proposed name and typed initial values locally. `build` needs a transaction
and crosses core's existing create-with-initial-values call once. Core checks
all values and leaves no instance on refusal. Reusing a built builder, including
adding values after build, is `NotAllowed`. Its name is an ordinary property
subject to normal name and concept-uniqueness rules (PYC-23).
A builder obtained from an instance that is not a concept fails at `build`,
as specified, rather than silently treating that instance as a concept.

## Versions, handles and lifecycle

`Version.layers` is the ordered tuple of LayerChange pairs from this handle to
the root. Compare and hash by all pairs, never by only the local counter or by
object address. With a transaction open, `get_version` returns its captured
base version. `commit` returns the handle's own number; an empty change returns
the previous number; merge returns the parent's number (PYC-33, PYC-34).

`at(int)` and `record_at(..., int)` interpret the integer in this handle's
layer and restore the ancestor base recorded by that change. `at(Version)`
uses the full requested view. A fixed handle can be fixed again only at an
allowed earlier/equal local change. Out-of-range local numbers, invisible
instances and versions refused by core are `NotThere`. `last_change_number`
returns the existing LayerChange type, including an ancestor handle UUID when
needed; do not replace it with a scalar or a new HistoryPosition API
(PYC-26, PYC-27, PYC-35, PYC-36).

History calls select exactly one layer with `layer_uuid`, defaulting to the
receiver's own layer. `previous` is the penultimate touch there and returns an
instance bound to that layer's fixed publication and recorded ancestry.
`history`, `last_property_change` and `changed_properties` expose the same
committed event records. Fixed readers bound every lookup by their captured
coordinates. No API compares parent and child local counters.

Direct parents are ordered UUIDs, empty at a root. `create_handle(mode,
parents=...)` prepends the receiver to additional parents; all must be distinct,
live, writable, outside transactions and in one runtime database. Resolution
uses each parent's whole visible view in order, retaining tombstones. A shared
ancestor has one coordinate in Version; incompatible frozen publications are
refused as `inconsistent_parent_versions`. With multiple parents, merge must
name its direct destination explicitly. Handle iteration deduplicates shared
descendants. See the addendum for precise errors and fixed-view semantics.

Transactions are per handle; separate handles can have open transactions
concurrently. A fixed or closed handle cannot write. Closing a handle preserves
reads but is refused while its transaction is open. A closed child or parent
cannot merge (CORE-107). Child creation requires every direct parent to be outside a transaction;
writer acquisition covers only those units, not the whole database.

Storage close/fork/reopen details are provider contracts consumed here, with
Python lifecycle guarantees described by PY-9/PY-10/PY-19/PY-50/PY-52. A closed
storage's old handles are not rebound after reopening. The memory owner can
retain its database while its session is closed. Fork detection and cleanup
belong to memory/shared; core-py supplies `NotAllowed` with reason `forked`,
not a second fork detector or a `ClosedStorage` replacement exception.

## Opening and rebuilding

PYC-11 is implemented by the folder-bound `DatabaseCatalog` ABC, immutable
`DatabaseInfo`/`DatabaseProblem` and shared `select_database` helper. Construction
binds the provider's location; applications call named create/list/open methods
without depending on its concrete storage class. Test Py implements an in-memory
catalogue. Native disk discovery remains a provider responsibility.

The root-handle journal filename stem is the symbolic database name. A directory
may hold several logical databases. With no selector, open exactly one or
refuse none/several by name; never choose the first file. Explicit stem,
root-journal filename and UUID selectors are distinct. Duplicate roots claiming
one database conflict. Listing preserves names, root-journal filenames, UUIDs
and provider problems, allowing unavailable symbolic fields for damaged sets.
Creation forwards the stem; related filenames share it with catalogue-owned
distinguishing suffixes. The root journal is `name.jrnl`, matching gyldan-catalog. Membership comes
from header UUID relationships, not prefixes.

Every folder open scans all files through the provider to build the header
catalogue and file UUID-to-handle/unit inventory, even with an explicit selector.
Opening cost may grow with directory size. Discovery is distinct from journal
replay and full body auditing. Core-py does not implement the scan.

Loading a handle opens and maps all existing segments in that handle's
selected working set before the handle is usable. This is provider work;
unrelated handles are not opened by that operation, and ancestor mapping
policy remains separate. A session may later need to attach a segment added
by another session or process. Its existing captured views keep their fixed
identities when later segments become available.

Provider opening outcomes are `AS_FOUND`, `BROUGHT_UP_TO_DATE`, `REBUILT` or
`AS_PUBLISHED`; memory reports `AS_FOUND`. A current state under rebuild is
unavailable until the complete result is published with its final handle-local
change known. Operations needing that state refuse as `DatabaseRefused`,
proposed reason `rebuilding`. A fresh open may refuse and be retried later,
never return a usable partially rebuilt handle. Read-only checks take no locks;
healthy writable opens exclude rebuild. A read already holding a complete
immutable view may finish, and retained stale views stay readable as their
captured state. The wrapper preserves these decisions without adding locks or
rebuild logic (PYC-41).

A copied directory preserves stored UUIDs but is another runtime database
instance. The future membership call must distinguish these instances rather
than equating stored UUIDs. Its identity representation remains open.

## Errors, commit outcomes and retained state

Use the six requirement-defined exceptions (PYC-9, PYC-29):

| Exception | Python base and meaning |
| --- | --- |
| `NotThere` | `KeyError`; the requested instance, value or historical state is absent. |
| `NotAcceptable` | `ValueError`; input or model value is not accepted. |
| `NotAllowed` | `RuntimeError`; present state forbids the operation. |
| `WriterBusy` | `RuntimeError`; the target writer permission is occupied. |
| `CommitOutcomeUnknown` | `OSError`; outcome is unknown, with handle and transaction UUID attributes. |
| `DatabaseRefused` | `RuntimeError`; provider opening/assembly refusal, replaced files or unavailable rebuild state. |

Each has a named reason. Preserve provider diagnostics without converting an OS
failure into `DatabaseRefused`: ordinary OS failures remain Python `OSError`
with the system error number. Do not introduce new public exception roots or
use message matching as an interface. A nonthrowing absent-value call returns
its default only for absence; invalid input, closed/stale state and I/O faults
still raise.

This existing exception route covers both opening the handle's existing
segments and later first access to a segment added after that opening. The
latter access may allocate or fail to open/map the file;
an ordinary provider I/O exception becomes `OSError`, preserving its system
cause and supplied operation/file diagnostics. Named damaged, missing or
replaced-state refusals keep their own classification. A lazy query/list/history
iterator can raise on later access, not only when created. No adapter converts
that failure to end-of-iteration, an empty result, zero or `None`. Read or
first-map I/O alone does not invoke PYC-39's commit-failure stale transition;
existing transaction failure and cleanup rules still apply. No new result or
error-wrapper API is needed.

An existing mapped segment can still need provider first-use checksum
verification after restart. Its errors follow the same route: ordinary I/O
stays `OSError`, while detected damage remains a named refusal. The warm
access cost applies only after mapping and required validation are complete;
mapping alone does not establish that state. Handle opening does not imply
a blanket checksum scan of every mapped segment.

PYC-37 requires outcome lookup on a fresh storage at the same original location,
using the error's handle UUID and transaction UUID. The attempt belongs to that
handle's journal; no label, candidate change number or copied folder substitutes
for it. Return `committed`, `not_committed` or `unknown`, with an optional local
change number only when a committed operation has one. Lifecycle commits may
have none. A successful no-change transaction is a journal rollback and its
lookup outcome is `not_committed`.

`not_committed` requires sufficient evidence. Partial/damaged/unavailable
evidence or a still-live attempt cannot be reported as absence. Ordinary
provider I/O faults retain their errors. Reopening alone is no proof. Lookup
never mutates, retries or rolls back anything. A retry gets a fresh transaction
UUID; its local number may be reused only after proven non-commit and if no
intervening numbered change consumed it (PYC-38).

Commit I/O failure, including unknown outcome, leaves the failed session and
existing API objects stale and nonwritable, not implicitly closed or discarded
(PYC-39). The C++ provider retains captured base and pending creations, values
and removals. Uncached properties, collections, references and schema remain
readable; a Python cache alone is insufficient. Retained ownership survives
fresh-session recovery and later allocation. These values neither prove commit
nor refresh to later state.

Mutation, starting/completing transactions, new handles/fixed views and
failed-session reopen refuse with `NotAllowed`, proposed reason
`stale_after_io_failure`. Writer cleanup releases writable capabilities while
keeping read ownership, so retained objects do not block recovery. Fresh open
or outcome lookup never revives or rebinds old objects. Explicit close and fork
retain their separate policies. Ordinary validation/non-I/O refusal and an
arbitrary read I/O error do not invoke this commit-failure transition.

## Required query support and remaining interface decisions

PYC-42 requires the condition tree, concept listing, query execution and rich
results now. The following exact Python shapes remain proposals; the provider
capabilities and no-follow-up-read guarantee are requirements.

| Proposed Python call/type | Required provider meaning |
| --- | --- |
| `Handle.instances_of(concept_id: str) -> QueryCursor` | Provider listing, including derived concepts and visible transaction creations. |
| `Handle.find(concept_id: str, condition: Condition) -> QueryCursor` | Provider evaluates the complete tree and captures the run's matching state. |
| Immutable `Condition` and leaf/look/test values | Mirror the inspectable core algebra (CORE-120), without a Python evaluator or text query language. |
| QueryCursor iteration | Bound ConceptInstance objects whose instance and actual concept identities come from the result, without `concept_of` follow-up. |
| QueryCursor metadata | Owning captured query-view identity and a finite deduplicated schema graph with explicit class-schema view/stamps, available before each result is exposed. |

The graph contains the actual concept, its ancestry and property definitions,
names, shapes, types and target metadata needed for class construction. Recursive
schema targets use identity links, not recursive instance-data loading. The
cursor can prepare descriptors once per distinct concept and share them among
results. Python retains the metadata it needs after iteration without a native
identification or schema lookup. No requirement eagerly loads every instance
property; ordinary attribute access remains subject to its own contract.

The condition tree has all-of, any-of and negation nodes over leaves selecting
single/any/one entry and equality, membership, range or existence. Python terms
and class/view validation belong to gyldan-python. Preserve exact numeric query
comparison, absence versus explicit null, defaults excluded from tests, and
`!=` as negated equality. Provider order is preserved; no new global order is
chosen here.

A run begins when iterated, after flushing pending object edits into the
current transaction without committing. The cursor pins membership and result
metadata. Its class-schema view/stamp is separate from the value view: inside
a transaction, predicates see pending values but generated classes use the
starting committed schema (PY-81/PY-98). Refuse object materialization for a
concept not yet committed (PY-86), using the provider's explicit unavailable-
class metadata result rather than suppressing a match or fetching another
view. The result's bound handle and the object
layer's canonical registry remain the original owning handle. Do not make
sibling handles/classes or permanently rebind existing objects for each run;
subsequent reads follow their owner's existing live/fixed/transaction rules.
Stable cursor metadata does not promise permanently frozen returned objects.

The implemented object-facing calls and one-read cold-reference/cache semantics
are specified in [OBJECT_LAYER_API.md](OBJECT_LAYER_API.md). The later
[CATALOG_AND_HISTORY_API.md](CATALOG_AND_HISTORY_API.md) supplies catalogue
selection, raw absence defaults, keyed store writes, explicit history, ordered
parents and derived lookup. These are current requirements with shared tests.

Native arbitrary-byte text remains a provider integration boundary: ENG-114
preserves arbitrary native bytes while Python property text is `str`. A native
adapter must choose a reversible conversion or a named boundary refusal and
must not claim lossless arbitrary-byte mapping without evidence. Filesystem
paths follow the separate PY-59 policy. Test Py has neither raw native bytes nor
filesystem access, so its conformance does not settle that adapter boundary.

## Conformance and acceptance

Publish pytest cases parameterized by one implementation fixture. Runtime
imports stay independent of pytest and providers. The suite can test pure
values/errors locally, but semantic conformance is executed by test-py and the
native memory/shared implementations. Folder, fork and crash evidence needs the
corresponding provider fixtures; a mock alone cannot establish it (PYC-7).

The random oracle is test-only and independent of provider implementation. It
tracks typed keys/values, staged and committed state, handle lineage and
versions. Exercise transactions on several handles, both child modes at several
depths, whole/selected merges, live/fixed reads and property history. Compare
after each operation and report the seed and compact reproducing trace.
History checks are explicitly per layer. Two 700-operation Query traces add
random trees after every operation, simultaneous transactions, full/selected
merges, typed numeric/null/reference values, NaNs and retained fixed views.

| Requirements | Required acceptance evidence |
| --- | --- |
| PYC-1, PYC-2, PYC-12, PYC-13 | Compiler-free standard-library runtime install/import; sole import root; no store/backend imports; pytest suite kept outside runtime imports. |
| PYC-3 | Every baseline method follows the mapping above; no journal codec or unapproved model semantics. |
| PYC-4, PYC-18 | Exact core UUID fixtures in multiple databases, text IDs, labels distinguished from UUIDs and no reserved identity aliases. |
| PYC-5, PYC-6, PYC-19, PYC-20 | Each accepted scalar/type pair and each refusal; arbitrary integer boundaries; no NUMBER narrowing; UNKNOWN/list/map value rejection; native float-bit preservation. |
| PYC-16, PYC-17 | Mixed numeric key/value equality and hash tests, position/integer equivalence, very large keys, negative-zero key normalization, NaN/tuple refusals and CORE-54 ordering. |
| PYC-7, PYC-8, PYC-32 | One provider registration, identical semantic cases, seeded multi-handle oracle; random Query trees checked after each operation through live and fixed handles. |
| PYC-9, PYC-29 | Exact six exception classes, builtin catch compatibility, named reasons, provider refusal and OS error separation; first-map and lazy-iterator I/O preserves diagnostics, never becomes absence or by itself makes the session stale. |
| PYC-10 | `get_property_or` returns the caller default on raw absence; present null and unrelated faults remain distinct. |
| PYC-11 | Folder provider tests named creation/listing/selectors, zero/one/many databases, duplicate roots, full-directory scan even with selection, and header-authoritative membership. |
| PYC-14, PYC-15, PYC-25, PYC-30 | Single/keyed misses, required with default, absent definition, explicit-null/removed defaults, historical defaults and invalid property names. |
| PYC-21, PYC-22, PYC-24 | New/own-revised/shared definitions; stable IDs; old-default removal before type change; inherited lookup; validation before writes and malformed attachments. |
| PYC-23 | Builder name/value checks, single-call initial creation, no residue after refusal, one build only and no setters after build. |
| PYC-26, PYC-27, PYC-28, PYC-31 | Bound-handle identity, earlier/equal fixed views and refusal bounds, absent earlier instance, depth-first children, within-layer history order and exact-concept lookup baseline. Explicit layer selection and opt-in derived lookup are tested. |
| PYC-33, PYC-34, PYC-35, PYC-36 | Independent parent/child counters, no-change commits, parent merge result, Version pair equality/hash, captured transaction base, full-version/scalar at and LayerChange ancestry identity. |
| PYC-37, PYC-38 | Error UUIDs and fresh-location lookup; numbered/unnumbered/no-change outcomes; evidence-backed non-commit versus unknown; fresh retry UUID and conditional number reuse. |
| PYC-39 | Local edits plus uncached reads retained across fresh recovery/allocation; stale mutation/start/complete/open refusals, no revival, separate explicit close. |
| PYC-40 | Ordered parent metadata, same database/no cycles, explicit destination, first-parent precedence, incompatible frozen-base refusal and root UUID equal to database UUID. |
| PYC-41 | Paused rebuild refuses affected new reads/transactions/opens, ready publication exposes final local change, already captured reads and stale snapshots survive; read-only checks take no locks and healthy writable opens exclude rebuild. |
| PYC-42 | Cold actual/derived concept results construct without further identification/schema reads; graph handles inherited/recursive descriptors; no eager all-property loading; stable run metadata and provider order; transaction start-schema versus pending-value views; canonical owner object identity. |

## Implementation sequence and completion

The pure Python package, catalogue contract, object-facing calls, explicit
history, multiple parents and shared conformance tests are implemented. Test Py
executes those suites; GCI tests all three installed Python packages together.
Native memory/shared consumers must implement the added calls and provide real
filesystem, durability, locking and recovery evidence for their own scope.

Completion means all current requirements have implementation evidence, with
explicitly deferred features still labelled as deferred. It is not achieved by
promoting a proposal, choosing an open semantic alternative or treating a
provider's API mismatch as a passing test. This repository can finish its
package and suite independently; whole-system conformance requires execution
by its consumers.
