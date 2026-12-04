# gyldan-core-py: requirements

Status: 17 November 2026. Current pure Python interface and conformance
requirements. The catalogue, explicit per-layer history, ordered multiple
parents and random Query extension are required now. Exact added calls and
provider limits are specified in [the API addendum](CATALOG_AND_HISTORY_API.md).

## Purpose

gyldan-core-py is the gyldan database as a Python program sees it: the
abstract classes for a storage, a handle and an instance, the value types,
the errors, and the tests any implementation must pass.

It is pure Python and has no implementation in it. It is the Python
counterpart of [gyldan-core](../../gyldan-core/dev-docs/REQUIREMENTS.md).

## Where it sits

- **Uses:** the Python standard library only.
- **Used by:** [gyldan-test-py](../../gyldan-test-py/dev-docs/REQUIREMENTS.md)
  and [gyldan-python](../../gyldan-python/dev-docs/REQUIREMENTS.md). See
  [the repository map](../../dev-docs/repo-map.md).
- **Python:** 3.12 or later.

## Requirements

### General

- **PYC-1.** It is pure Python and imports nothing outside the standard
  library. Installing it needs no compiler.
- **PYC-2.** It contains no store. A store is a class elsewhere that
  implements these abstract classes.
- **PYC-3.** It states the same model as gyldan-core. Where the two differ in
  form, each call here has one meaning in gyldan-core's terms, and this
  repository says what it is, in the table under the interface.
- **PYC-4.** Instances and handles are named by text ids. A UUID is its text
  form.
- **PYC-5.** A value travels with its property type, so that a number that is
  an integer and one that is a float are told apart, and an integer of any
  size is a `bigint`.
- **PYC-6.** A Python `int` of any size is accepted wherever an integer is.
- **PYC-7.** It supplies the conformance tests: each states one rule of the
  interface, and the whole suite is run against any implementation by naming
  that implementation in one place. The suite uses only the calls of the
  interface below. A case that needs a call added later is added with that
  call.
- **PYC-8.** The suite includes a long random run, checked at every step
  against a model written in the test. The run covers transactions open on
  several handles at once, children of both modes several levels deep, merges
  of everything and of a selection, reads through live and fixed handles, and
  the changes that touched a property.
- **PYC-32.** The random run also runs a random condition tree after every step, through a live or
  a fixed handle, and compares the answer with the model's.
- **PYC-9.** The errors an implementation raises are classes defined here, so
  that a caller catches the same class whichever implementation is behind the
  interface.
- **PYC-10.** A read of a value that is not there has a form that returns a
  default and raises nothing.
- **PYC-12.** Its tests are written for `pytest`.
- **PYC-13.** It is installed as `gyldan-core-py` and imported as
  `gyldan_core`. It shares no import root with any other package, so it can
  be installed alone.
- **PYC-11.** How a database is opened, created and chosen from a folder that
  holds several is part of the interface, so that a caller is not written
  against one implementation's opening call. A folder can hold several
  logical databases. A database's symbolic name is the filename stem of its
  root-handle journal. Opening a folder without a selector opens its sole
  database; none or several is a named refusal, never a choice of the first
  entry found. An explicit selector can name the root journal by its filename
  or stem. Listing gives callers those names and the corresponding database
  UUIDs. Creating a database accepts its symbolic name. Its related files
  use the same stem with distinguishing suffixes, as the catalogue defines;
  headers and UUID relationships still determine membership. Duplicate root
  journals claiming one database are a conflict, not separate choices.
  Every folder open scans all files in that directory through its provider
  to build the header catalogue and file UUID-to-handle/unit inventory,
  including when an explicit selector is supplied. Opening cost is not
  promised independent of directory size. This discovery scan is distinct
  from journal replay or a full file-body audit. The common calls are `DatabaseCatalog.create`, `databases` and `open`,
  specified in [the catalogue API](CATALOG_AND_HISTORY_API.md#database-folders).

### Values and keys

- **PYC-19.** A value carries a concrete type and is a single value.
  `UNKNOWN` is the declared type of a property only: a value tagged `UNKNOWN`
  is refused. A list or a map is held as a keyed property, never as one
  value. A list is a property keyed by position, with no stored length.
- **PYC-20.** For each property type the interface states the Python type a
  value must have and the type a read returns, in the table under the
  interface. A value of any other Python type is refused with the
  not-acceptable error. An integer and a float come back as their own Python
  types.
- **PYC-16.** A key is `None`, an `int` of any size, a `str`, a `bool` or a
  `float`. Keys of different kinds name different entries, including ones
  Python treats as equal: `1`, `1.0`, `True` and `"1"` are four entries. A
  position in a list and an integer key are one kind, an `int`: nothing
  tells them apart, and position 2 and the integer key 2 are one entry. A
  float key of negative zero is the key zero. Any other key, or a NaN, is
  refused with the not-acceptable error.
- **PYC-17.** `PropertyKey` and `PropertyValue` compare and hash by kind as
  well as by value. `PropertyKey(i, "tags", 1)`, `PropertyKey(i, "tags", 1.0)`
  and `PropertyKey(i, "tags", True)` are three members of a set, and a
  `PropertyValue` holding `1` differs from one holding `1.0`.
- **PYC-18.** The ids of the built-in concepts are the text of the UUIDs
  gyldan-core fixes. Every implementation returns them, in every database.

### Reads

- **PYC-14.** A read of a single value that is not there applies the
  property's definition. It raises the not-acceptable error if the instance's
  concept does not have the property, or if the property is required, even
  when it also has a default. Otherwise it returns the definition's default
  if there is one, and raises the not-there error if there is none.
- **PYC-15.** A read of a keyed entry that is not there always raises the
  not-there error, whatever the definition says.
- **PYC-30.** A property name that is not valid text, such as `None`, a
  number, bytes, a tuple or text that cannot be encoded, is treated as a
  property that is not defined, and is refused with the not-acceptable
  error.
- **PYC-31.** `get_concept_instance` raises the not-there error for an
  instance that is not an instance of the named concept. An explicit
  `include_derived=True` also accepts derived concepts; the default stays exact.

### Concepts and definitions

- **PYC-21.** `define_property` creates a definition and attaches it to the
  concept. A refused creation or attachment leaves the pending transaction
  unchanged. On a name the concept itself already has, it revises that
  definition instead: the definition keeps its identity, the same id is
  returned, every concept sharing it sees the revision, and the old default
  is removed when none is given. A revision takes the old default away
  before it writes the type, so that the type can change. It refuses with
  the not-acceptable error, before anything is written, a name that is not
  text or is empty, a type that is not a property type, a `required` that is
  not a `bool`, and a default whose type is not the property's. It needs a
  transaction.
- **PYC-22.** `use_property` attaches a definition that is already there to
  the concept, under the definition's own name. It refuses, with the
  not-acceptable error, a definition that lacks a name, a type or `required`,
  and an instance that is not a property definition. It needs a transaction.
- **PYC-24.** `get_property_definitions` and `get_property_definition` answer
  for the properties a concept has, its own and inherited.
  `get_property_definition` raises the not-acceptable error if there is none
  under the name. `define_property` looks at the concept's own only.
- **PYC-25.** A default that is an explicit null is different from no
  default: a read returns the null, and once the default is removed the read
  raises the not-there error. A default has its property's declared type. A
  default is read as it was at the change being read. Changing it adds no
  change to any instance that reads it.
- **PYC-23.** A builder builds one instance of the concept it was got from,
  and builds once: a second `build`, and a value given to it after it has
  built, are refused with the not-allowed error. `build` needs a
  transaction. Its name is written as the instance's `name` property and
  each value given to it is written as a property, all under the checks of an
  ordinary write. So a name that is not empty is refused where the concept
  has no `name`, an empty name is refused for a new concept, and so is a
  concept name already taken. A builder got from an instance that is not a
  concept fails at `build`. If anything is refused, nothing of the instance
  is left in the transaction. `create_instance` is the same with no name and
  no values.

### Change numbers and versions

- **PYC-33.** A change number is an `int` and belongs to one handle: each
  handle numbers its own changes, and the same number in a child and in its
  parent is unrelated (CORE-130 of gyldan-core). `commit` returns a number
  of the handle's own layer, and the number the handle already had when the
  transaction changed nothing. `merge` and `merge_to_parent` return a number
  of the parent's layer.
- **PYC-34.** `get_version()` returns the receiver's complete capture. Its
  immutable `Version` wraps the generated TAUT `CaptureGraph` and compares
  and hashes by canonical bytes. `to_bytes()` and `to_text()` round-trip
  through validating constructors. `layers` derives first-encounter
  depth-first precedence. A transaction retains its starting capture.
- **PYC-35.** `at` takes a `Version`, or an `int` that is a change number of
  the handle's own layer. Given the `int`, the handle is fixed at that change
  and reads its parents at the base the change recorded (CORE-133).
  `record_at` takes the same.
- **PYC-36.** `last_change_number` returns a `LayerChange` in an explicitly
  selected layer. `layer_uuid` defaults to the receiving handle's own UUID.
  It never orders unrelated local counters or implicitly falls back to an
  ancestor. `history`, `previous`, `iterator_for` and `last_property_change`
  use the same selection and fixed-view bounds. `changed_properties` accepts
  an explicit `LayerChange`. See the history API for empty and prefix cases.

### History and handles

- **PYC-40.** Children have ordered distinct same-database parent links. The
  first parent owns the child and lists it in creation order. Each overlay link
  tracks live captures and each COW link retains its full birth capture.
  Receiver-local writes and tombstones take precedence. Inherited resolution
  keeps the latest eligible write from each source, removes all causally
  superseded candidates, and uses first-admitting link precedence to break ties.
  Multi-link merge requires an explicit direct destination.

- **PYC-26.** `previous` returns the instance as of the last earlier change
  that touched it in the selected layer, bound to that layer's handle fixed at
  that publication and its recorded ancestry, or `None` with fewer than two touches. `record_at` is the instance through the handle fixed as `at`
  fixes it, and raises the not-there error if the instance is not visible
  then. `at` raises the not-there error for a change number below zero or
  above the handle's own latest, and for a version gyldan-core refuses
  (CORE-31). `get_handle` on an instance returns the exact live or fixed
  handle the instance is bound to.
- **PYC-27.** `at` works on a handle that is already fixed, for any change
  of its own layer at or before the one in its version. The history calls on
  a fixed handle answer as of its version.
- **PYC-28.** `iterator` yields the handle and then each of its descendants,
  depth first, in the order they were made. `iterator_for` yields the handle
  fixed at each change that touched any of the given properties, those of
  one layer oldest first. Callers explicitly choose a layer; unrelated counters are never merged
  into a synthetic chronology. An ancestor selection returns fixed handles
  belonging to that ancestor layer with its recorded ancestry.

### Queries and result metadata

- **PYC-42.** The interface provides concept-instance listing, condition-tree
  queries and the Python form of the condition tree now. These capabilities
  are required for the object layer, not deferred query features; exact type
  and method spellings remain proposed. The tree mirrors gyldan-core's
  inspectable all-of, any-of and negation nodes and property look/test leaves
  (CORE-41 and CORE-120). The provider evaluates it, never Python filtering.
  Both listing and query results provide the instance UUID, actual concept
  UUID, captured query-view identity and the schema/class metadata needed
  to construct that concept's instances without further identification or
  schema reads. The native wrapper exposes bound `ConceptInstance` objects
  using those carried identities and metadata. It does not eagerly read
  every property of each instance (CORE-19).

  A cursor may share a finite, identity-keyed descriptor graph among results,
  with metadata available before the corresponding result is exposed.
  Recursive concept targets are links in that graph, not recursive loading
  of target instance data. Query membership and captured metadata remain
  stable for the run. The class-schema view/stamp is explicit and distinct
  from the query's value view: inside a transaction, predicates see staged
  values while class construction uses the starting committed schema
  (PY-81 and PY-98). An uncommitted concept cannot be materialized as an
  object (PY-86): the result explicitly reports unavailable class metadata
  for that case rather than dropping the match or reading another view.

  Results stay bound to the requesting handle. The object layer uses that
  handle's existing canonical object registry, not sibling query handles or
  classes; it never rebinds an existing object permanently to a query run.
  Subsequent object reads follow the owning handle's existing live, fixed
  or transaction rules (PY-79 and PY-80). The provider's result metadata
  removes follow-up identification/schema reads without altering those
  object lifetime rules. Results preserve provider order and include each
  visible instance of the concept or a derived concept once (CORE-40).

### Commit outcome lookup

- **PYC-37.** A storage answers the outcome of one transaction attempt by
  the UUID of its handle and the UUID of the transaction, both as text
  (CORE-140 through CORE-142). A handle has at most one transaction open;
  its attempt is recorded in that handle's own journal. After an uncertain
  commit, the caller opens a fresh storage at the same database location
  and asks about those identities. A copied folder with matching stored
  UUIDs is not a substitute for that location. The answer is `committed`,
  `not_committed` or `unknown`.
  A committed answer carries the handle-local change number when the
  operation has one; an unnumbered lifecycle operation can be committed
  without one. The other answers carry no change number. `not_committed`
  requires sufficient evidence; a partial scan, damage or an unfinished
  attempt that may still commit gives `unknown`, not an invented absence.
  Provider I/O failures retain their normal error reporting. A successful
  no-change transaction is recorded as a rollback (CORE-78), so its journal
  outcome is `not_committed` despite the successful no-change API return.
  Reopening alone need not settle the outcome, and lookup does not retry the
  attempt or commit or roll back anything.
- **PYC-38.** A retry is a new transaction attempt with a fresh transaction
  UUID. It can receive the same handle-local change number only when the
  original attempt is established as not committed and no intervening
  numbered change on that handle has consumed the number. A lifecycle or
  no-change operation that takes no number does not consume it. A change
  number never identifies the uncertain attempt, and the wrapper never
  retries automatically.
- **PYC-39.** A commit I/O failure, including an unknown commit outcome,
  makes the failed storage session and its existing API objects stale, not
  implicitly closed or discarded (CORE-143). Existing handles and instances,
  including concept instances exposed by the C++ provider, remain readable
  through the retained base view and local changes, including creations and
  removals. This includes previously unread properties, collections and
  references, not just warmed caches. Their retained values do not prove
  that the attempt committed. Mutation, starting or completing a transaction,
  opening another handle or fixed view and reopening through the failed
  session are refused with a named state reason,
  proposed as `stale_after_io_failure`. A fresh storage may open the same
  location for recovery and lookup, but never makes old objects writable
  again or silently rebinds them. Writer cleanup releases writable
  capabilities without losing retained read ownership or blocking fresh
  recovery. Explicit close remains a separate operation with its existing
  contract. This rule concerns commit I/O failure, not an arbitrary read
  I/O error.
- **PYC-45.** A proven noncommitted staging append failure follows CORE-149:
  the provider restores the failed transaction's pinned start view and raises
  `StagingIOError`, preserving the original I/O cause and handle/transaction
  UUIDs. Existing live instances remain usable, pending-only creations become
  nonexistent, and captured immutable views keep their capture contracts.
  A failed explicit transaction stays open but accepts no further mutation;
  commit/rollback reports the cause again, consumes its end notification and
  ends it. A new transaction uses the same open session and existing objects
  after internal writer recovery. Other handles remain independent. An implicit
  attempt, including a failed begin before context entry, leaves no phantom
  caller transaction. Bindings distinguish this transition by type/attributes,
  never by error text or by treating every `OSError` as a staging failure.

### Errors

- **PYC-41.** While a unit is being rebuilt, its affected current state is
  unavailable for normal reads and new transactions until rebuilding has
  completed and the final handle-local change number is known and published
  (CORE-145). A read that already captured a complete immutable view may
  finish using that view.
  A folder provider's refusal crosses this interface as `DatabaseRefused`,
  with the proposed reason `rebuilding`. Read-only availability checks take
  no locks; the provider excludes rebuild while healthy writable opens
  remain. No opening call returns a usable handle onto a partially rebuilt
  state. A fresh open may be refused and retried later. Previously retained
  stale views (PYC-39) remain readable as their captured state, not as the
  current state being rebuilt. The Python interface preserves this provider
  contract without implementing its own rebuild or locking protocol.
- **PYC-29.** There are six error classes, each with a named reason: not
  there, which extends `KeyError`; not acceptable, which extends
  `ValueError`; not allowed in the present state, which extends
  `RuntimeError`; writer busy, which extends `RuntimeError`; commit outcome
  unknown, which extends `OSError`; and database refused, which extends
  `RuntimeError`. So `except KeyError` and `except ValueError` keep the
  meanings "not there" and "not acceptable". The first five are raised in
  the cases gyldan-core names for their kinds. A call on a storage in a
  child of `fork` is among them, as not allowed in the present state
  (CORE-139 of gyldan-core), and a call on a storage that has been closed is
  not allowed in the present state too. Database refused is raised when a
  database cannot be made or opened as asked, and when a later call is
  refused because the database has to be opened again, as after its files
  were replaced, with the reason the implementation that opens it names. A
  failure of the operating system is Python's own `OSError`.
  Commit outcome unknown also carries the handle UUID and transaction UUID
  for the attempt, preserving gyldan-core's identities without substituting
  a handle label or a possible change number (PYC-37). An unavailable state
  during rebuild uses the refusal of PYC-41, including on a later read.

## Object-layer API additions (17 November 2026)

- **PYC-43.** The public contract now includes keyed enumeration/removal,
  own-definition enumeration, runtime database identity, handle state,
  captured read snapshots, complete schema/instance descriptions and combined
  value/default/view/reference-metadata readings, including a distinct map
  insertion-order selector, and atomic map placement upsert. The exact signatures are in
  [OBJECT_LAYER_API.md](OBJECT_LAYER_API.md) and the package ABCs. Providers
  implement these calls; object consumers never inspect provider-private state.
- **PYC-44.** `gyldan_core.query` owns the one Python query algebra mirroring
  gyldan-query's Condition/Look/Test/Bound shape. Core Py re-exports the same
  types. Tagged `QueryKey` values preserve none/boolean/integer/float/text
  identity and ordering, arbitrary integer magnitude, normalized real zero,
  and NaN-key refusal. A no-key selector is not an entry. NaN query literals
  and empty leaf properties are refused on construction, including in otherwise
  unused branches. Stored NaN values remain permitted and fail numeric matches.

## Migration preparation and assessment

- **PYC-46.** An idle handle configures an endpoint-scoped
  `MigrationRunner` or clears it with `None`. It accepts a normalized
  `MigrationProposal` and issues a `PreparedMigration` holding committed
  read captures. The proposal defaults to `ValidatorRetention.REQUIRE_REPAIR`.
  The deprecated `ValidatorRetention.RETAIN_EXISTING` policy requires an
  explicit selection. `check_migrations(prepared, report)` assesses those
  captures with immutable source and detached target views. Preparation
  and assessment create no transaction, model writes or journal records.
- **PYC-47.** The provider delivers one `MigrationReportRow` per finding
  and counts the delivered row before obeying a stop request. A stopped
  scan returns an incomplete, ineligible `MigrationAssessment`. A complete
  assessment with zero blocking rows is eligible. The issuing provider
  validates the opaque capture and endpoint identities.
- **PYC-48.** The Python types and canonical evidence digests match the
  [migration contract](../../dev-docs/MIGRATION_CONTRACT.md#3-stored-vocabulary-and-canonical-identity).
  Values and keys preserve their types, and provider callbacks retain their
  synchronous mutation guard while executing user Python.
  `MigrationFailed` extends `NotAcceptable` and preserves migration, handle,
  record and phase context together with the underlying Python cause.
  `SchemaChanged` extends `NotAllowed`.

- **PYC-49.** `transaction_info()` reports the provider's active
  transaction attempt, origin, committed base, logical revision and
  rollback-only state. An idle endpoint returns `None`. An explicit start
  adopts an active migration-read attempt on the same endpoint. Installing the
  migration vocabulary and explicit `ensure_migrated(instance_id)` each
  require an active transaction.
- **PYC-50.** Instance, property and cursor metadata identify affected
  concepts through `QueryMetadata.migration_aware`. Their class metadata
  describes the effective migration schema. A metadata-only description can
  resolve that graph without enlisting a writer. A property read uses the
  applicable live or captured mode when conversion is needed.
- **PYC-51.** `stage_schema_change(expected_attempt, prepared, assessment)`
  verifies the caller's active attempt and opaque provider authority. The
  provider stages the schema and its exact-definition Migration record in
  that attempt. The caller owns commit or rollback.

## Interface

Module `gyldan_core`.

```python
class HandleEnum(Enum):
    COW = "cow"
    OVERLAY = "overlay"

@dataclass(frozen=True)
class HandleId:
    id: str

class PropertyType(Enum):
    STRING = "string"
    BYTES = "bytes"              # immutable binary data
    NUMBER = "number"            # a 64-bit integer or a float
    BIGINT = "bigint"            # an integer of any size
    BOOLEAN = "boolean"
    NULL = "null"
    CONCEPT_INSTANCE = "concept_instance"
    UNKNOWN = "unknown"          # the declared type of a property only (PYC-19)

class AllKeysEnum(Enum):
    ALL = "all"

Key = int | str | bool | float | None     # PYC-16; None for a single value

@dataclass(frozen=True)
class PropertyKey:                        # equality and hashing: PYC-17
    record_id: str
    property_name: str
    property_instance_id: Key             # the key of an entry; None for a single value

@dataclass(frozen=True)
class PropertyValue:                      # equality and hashing: PYC-17
    value: Any                            # by property type: see the table below
    property_type: PropertyType

@dataclass(frozen=True)
class LayerChange:                        # PYC-36: one change, by its handle and its number
    handle_uuid: str
    change_number: int

@dataclass(frozen=True)
class Version:                            # PYC-34
    graph: CaptureGraph                  # owned export of the canonical graph
    layers: tuple[LayerChange, ...]       # first-encounter precedence
    def to_bytes(self) -> bytes: ...
    def to_text(self) -> str: ...

class TransactionStatus(Enum):            # PYC-37; spelling proposed
    COMMITTED = "committed"
    NOT_COMMITTED = "not_committed"
    UNKNOWN = "unknown"

@dataclass(frozen=True)
class TransactionOutcome:
    status: TransactionStatus
    change_number: int | None             # handle-local; None for unnumbered commits or non-committed results

ROOT_CONCEPT_ID = "92bf4a45-2d96-5038-868e-e92ccefc6052"            # PYC-18
ROOT_CONCEPT_NAME = "concept"
ROOT_PROPERTY_CONCEPT_ID = "0a99b202-ba30-5448-937c-34fd2983fb63"   # PYC-18
ROOT_PROPERTY_NAME = "property"


# Errors (PYC-9, PYC-29). Each has a `reason`: the named reason, as text.
class NotThere(KeyError): ...             # something asked for is not there
class NotAcceptable(ValueError): ...      # a value given is not acceptable
class NotAllowed(RuntimeError): ...       # the call is not allowed in the present state
class WriterBusy(RuntimeError):
    unit: str                             # UUID of the contended unit
class CommitOutcomeUnknown(OSError):      # failed session stays stale; recovery uses a fresh storage
    handle_uuid: str
    transaction_uuid: str
class DatabaseRefused(RuntimeError): ...  # a database cannot be made or opened as asked, or has to be opened again


class ConceptBuilder(ABC):
    def get_concept_name(self) -> str: ...
    def set_property(self, property_name: str, value: PropertyValue) -> None: ...
    def set_keyed_property(self, property_name: str, property_instance_id: Key,
                           value: PropertyValue) -> None: ...
    def build(self) -> str: ...            # the new instance's id; raises if refused (PYC-23)


class ConceptInstance(ABC):
    def get_handle(self) -> "Handle": ...
    def get_instance_id(self) -> str: ...
    def get_concept_id(self) -> str: ...

    # For an instance that is a concept
    def get_concept_name(self) -> str: ...
    def get_property_definitions(self) -> dict[str, "ConceptInstance"]: ...
    def get_property_definition(self, property_name: str) -> "ConceptInstance": ...
    def define_property(self, name: str, property_type: PropertyType, required: bool,
                        default: PropertyValue | None = None) -> str: ...
    def use_property(self, property_id: str) -> None: ...
    def create_instance(self) -> str: ...
    def get_concept_builder(self, concept_name: str) -> ConceptBuilder: ...

    # For any instance
    def get_property(self, property_name: str) -> PropertyValue: ...
    def get_keyed_property(self, property_name: str, property_instance_id: Key) -> PropertyValue: ...
    def set_property(self, property_name: str, value: PropertyValue) -> None: ...
    def set_keyed_property(self, property_name: str, property_instance_id: Key,
                           value: PropertyValue) -> None: ...
    def remove_property(self, property_name: str) -> None: ...


class Condition:                         # PYC-42; exact Python shape proposed
    # Immutable, inspectable equivalent of core's Condition/Look/Test values.
    ...


class QueryCursor(ABC):                  # PYC-42; exact metadata accessors proposed
    # Owns stable query-view identity and complete per-concept descriptors.
    # Each descriptor carries its separate class-schema view/stamp.
    def __iter__(self) -> Iterator[ConceptInstance]: ...
    def metadata(self, instance: ConceptInstance): ...


class Handle(ABC):
    def get_id(self) -> str: ...
    def get_version(self) -> Version: ...  # PYC-34
    def close(self) -> None: ...

    # Instances
    def get_instance(self, instance_id: str) -> ConceptInstance: ...
    def get_concept(self, concept_name: str) -> ConceptInstance: ...
    def get_concept_instance(self, concept_name: str, instance_id: str, *, include_derived: bool = False) -> ConceptInstance: ...

    # Required query support; exact spellings proposed (PYC-42)
    def instances_of(self, concept_id: str) -> QueryCursor: ...
    def find(self, concept_id: str, condition: Condition) -> QueryCursor: ...

    # Store properties
    def get_store_property(self, property_name: str) -> PropertyValue: ...
    def set_store_property(self, property_name: str, value: PropertyValue) -> None: ...
    def get_keyed_property(self, property_name: str, property_instance_id: Key) -> PropertyValue: ...

    # Transactions
    def start_transaction(self) -> Self: ...
    def commit(self) -> int: ...           # the change number, of this handle's layer (PYC-33)
    def rollback(self) -> None: ...

    # History
    def at(self, version: Version | int) -> Self: ...                 # PYC-35
    def record_at(self, instance_id: str, version: Version | int) -> ConceptInstance: ...
    def previous(self, instance_id: str, *, layer_uuid: str | None = None) -> ConceptInstance | None: ...
    def last_change_number(self, instance_id: str, *, layer_uuid: str | None = None) -> LayerChange: ...  # PYC-36
    def iterator(self) -> Iterator[Self]: ...
    def iterator_for(self, properties: set[PropertyKey], *, layer_uuid: str | None = None) -> Iterator[Self]: ...

    # Children
    def create_handle(self, mode: HandleEnum | None = None, *, links: tuple[tuple[Handle, HandleEnum], ...] | None = None, parents: tuple[Handle, ...] = ()) -> Self: ...
    def merge(self, *, parent: Handle | None = None) -> int: ...            # a change number of the parent's layer (PYC-33)
    def merge_to_parent(self, keys: set[PropertyKey] | AllKeysEnum, *, parent: Handle | None = None) -> int: ...


class StorageIf(ABC):
    def get_handle(self, key: str) -> Handle: ...
    def transaction_outcome(self, handle_uuid: str,
                            transaction_uuid: str) -> TransactionOutcome: ...  # PYC-37; spelling proposed
```

The Python value of each property type (PYC-20):

| Property type | A value written is | A read returns |
| --- | --- | --- |
| `STRING` | a `str` | a `str` |
| `BYTES` | `bytes` | `bytes` |
| `NUMBER` | an `int` that fits 64 bits signed, or a `float`; never a `bool` | an `int` or a `float`, as it was written |
| `BIGINT` | an `int` of any size; never a `bool` | an `int` |
| `BOOLEAN` | a `bool` | a `bool` |
| `NULL` | `None` | `None` |
| `CONCEPT_INSTANCE` | the id of an instance the handle can see, as text, or `None` for a null reference | the same |
| `UNKNOWN` | never the type of a value | never |

What each call means in gyldan-core's terms (PYC-3). The names on the right
are calls of gyldan-core's `Handle` unless marked.

| Call | In gyldan-core's terms |
| --- | --- |
| `StorageIf.get_handle` | `Storage::get_handle` |
| `StorageIf.transaction_outcome` | `Storage::transaction_outcome`, using the handle and transaction UUIDs; preserve status and optional local change number |
| `Handle.get_id` | `label` |
| `Handle.get_version` | `version` |
| `Handle.close` | `close` |
| `Handle.get_instance` | `concept_of`, to see that the handle can see the instance; the result is bound to the handle |
| `Handle.get_concept` | `find_concept` |
| `Handle.get_concept_instance` | `find_concept` and `concept_of`, compared |
| `Handle.instances_of`, `find` | The corresponding core query/list call; preserve carried instance/concept identities, captured query view and class-schema metadata without follow-up identification or schema reads (PYC-42) |
| `QueryCursor` iteration and metadata | The provider's query result and descriptor graph; bind instances to the requesting handle and preserve provider order |
| `Handle.get_store_property` | `try_get_store` with no key; the not-there error if there is none |
| `Handle.get_keyed_property` | `try_get_store` with the key; the not-there error if there is none |
| `Handle.set_store_property` | `set_store` with no key |
| `Handle.start_transaction`, `commit`, `rollback` | the calls of the same names |
| `Handle.at` | `at`, of a version or of a change number |
| `Handle.record_at` | `at`, then as `get_instance` |
| `Handle.previous` | `last_change`, `change_before` and `at` |
| `Handle.last_change_number` | `last_change` |
| `Handle.iterator` | the handle, then `children` of each handle met, depth first |
| `Handle.iterator_for` | `changes_touching`, then `at` for each change |
| `Handle.create_handle` | `create_handle` |
| `Handle.merge` | `merge_all_to_parent` |
| `Handle.merge_to_parent` | `merge_to_parent`; with `AllKeysEnum.ALL`, `merge_all_to_parent` |
| `ConceptInstance.get_handle` | none: the handle the instance is bound to |
| `ConceptInstance.get_instance_id` | none: the id the instance was got by |
| `ConceptInstance.get_concept_id` | `concept_of` |
| `ConceptInstance.get_concept_name` | `concept_name` |
| `ConceptInstance.get_property_definitions` | `all_property_definitions` |
| `ConceptInstance.get_property_definition` | `property_definition` |
| `ConceptInstance.define_property` | on a new name: `create_property_definition` with the owning concept, the name, and initial definition properties. On a name the concept itself has: `set` on that definition, and `remove` of its `default` when none is given |
| `ConceptInstance.use_property` | `concept_of`, to see that the instance is a property definition; `try_get` of the definition's `name`, `property_type` and `required`; then `set` of one entry of the concept's `properties` |
| `ConceptInstance.create_instance` | `create_instance` with no name and no initial values |
| `ConceptInstance.get_concept_builder`, then `ConceptBuilder.build` | `create_instance` with the name and the builder's values |
| `ConceptInstance.get_property` | `reading`, then the rule of PYC-14 |
| `ConceptInstance.get_keyed_property` | with a key: `get`. With `None`: as `get_property` |
| `ConceptInstance.set_property`, `set_keyed_property` | `set` |
| `ConceptInstance.remove_property` | `remove` with no key |

## Tests required

- The conformance suite, which this repository cannot run alone. It is run by
  gyldan-test-py and gyldan-python on their implementations.
- The value types: equality and hashing of `PropertyKey` and `PropertyValue`,
  including keys and values that Python treats as equal (PYC-17).
- The error classes: each is caught by the Python exception it extends
  (PYC-29).
- `Version` and `LayerChange`: graph equality and hashing for versions, coordinate equality for layer changes (PYC-34).
- Commit-outcome values and error identities: preserve all three statuses,
  optional handle-local change numbers and both UUIDs (PYC-29, PYC-37).
- Separate opening tests for a folder-capable provider cover creation under
  a symbolic name and listing names with database UUIDs; opening with zero,
  one or several logical
  databases; explicit stem and root-journal filename selection; and duplicate
  root-journal refusal. Child journals and segment files do not increase the
  count of selectable databases. These cases do not require a memory-only
  provider to implement folders (PYC-11).

The conformance suite covers at least:

- PYC-37 and PYC-38: lookup by the error's handle/transaction UUIDs after
  opening a fresh storage at the original location; numbered and unnumbered
  committed operations; evidence-backed non-commit; unknown for insufficient evidence
  or a still-live unfinished attempt. A lookup targets the requested handle,
  not a global change number. A retry has a fresh transaction UUID; local
  number reuse requires proven non-commit and no intervening numbered change
  consuming it. A successful no-change operation has no committed journal
  transaction. I/O errors are not silently converted to lookup answers.
- PYC-39: after commit I/O failure, retained objects read local changes and
  previously unread scalar, collection, reference and schema values, including
  after fresh-session recovery and subsequent allocation. Mutation, starting
  or completing a transaction, new handles/fixed views and failed-session
  reopen are refused by the stale-state reason. Opening a fresh storage and
  resolving the outcome never rebinds or restores writability to the old
  objects. Explicit close is tested separately from entering stale state.
- PYC-40, with provider lineage fixtures: an empty direct-parent list for a
  root and one or more ordered links for a child;
  parent identity is in the same logical database, cycles are refused, and
  the root may share the database UUID. Preserve the distinction between
  direct parents and the complete ancestor `Version`; ordered precedence,
  tombstones, explicit merge destination, distinct shared ancestor captures and
  failure-atomic creation are covered by shared/provider tests.
- PYC-41, with a folder provider: while a rebuild is paused, affected current
  reads, new transactions and fresh opens needing that state refuse with
  `DatabaseRefused` and reason `rebuilding`. A read already holding a complete
  view may finish. After completed publication new reads expose the final
  handle-local change. Previously retained stale reads keep their old values.
  Verify provider read-only checks take no locks and healthy writable opens
  exclude rebuild; the wrapper adds no locks of its own.
- PYC-42: listing and queries return each matching actual-concept instance
  with the complete metadata needed for first materialization, including a
  cold derived concept, inherited definitions and recursive target schemas.
  Count no follow-up identification or schema reads and no eager reads of
  all instance properties. Compare condition results with core semantics,
  preserve provider order, and verify stable run membership/metadata while
  later writes occur. Inside a transaction, predicates see pending values
  while classes use starting committed schema; uncommitted concepts refuse
  object materialization. Canonical lookup/query/reference object identity
  remains the object layer's guarantee. PYC-32 additionally checks random trees after every operation against an
  independent oracle, through live and fixed handles.
- The built-in concepts under their ids, in two databases (PYC-18).
- Values: each property type with the Python types it takes and returns, and
  each refusal (PYC-19, PYC-20).
- Keys: one entry for each kind, a tuple and a NaN refused, and an integer
  key of any size (PYC-16).
- A value that is not there: required, with a default, with neither, not
  defined, and under a key (PYC-14, PYC-15); a name that is not text
  (PYC-30).
- Definitions: defined, shared, revised and used; inherited ones; defaults,
  a null default among them, read at an earlier change (PYC-21, PYC-22,
  PYC-24, PYC-25).
- A builder: each refusal, and nothing left behind (PYC-23).
- Change numbers and versions: a child and its parent numbered apart, and
  what `commit` and a merge return (PYC-33); the version of a root, of an
  overlay before and after its parent commits, and of a copy-on-write child
  (PYC-34); `at` of a version and of a change number, the second reading the
  parents at that change's base (PYC-35); the last change of an instance in
  the explicitly selected own or ancestor layer (PYC-36).
- History: `previous`, `record_at`, `at` at and beyond each end, a fixed
  handle fixed again (PYC-26, PYC-27); `iterator` over a tree of handles and
  `iterator_for` (PYC-28).
- The random run of PYC-8.

## Out of scope

- Any store.
- Objects generated from concepts, queries as objects, folders and
  migrations: [gyldan-python](../../gyldan-python/dev-docs/REQUIREMENTS.md).

## Provider work outside this package

The common catalogue, random-query extension and multiple-parent APIs are now
required and implemented by Test Py. Core Py contains no disk scanner, native
wrapper, durability, recovery or interprocess lock implementation. Those must
pass the same contract with provider-specific fault and filesystem evidence.
Memory-catalogue tests establish selection/session semantics only.

Existing text IDs, `HandleId`, iterator names and exact-membership defaults are
retained. Additional convenience calls and their exact signatures are in
[CATALOG_AND_HISTORY_API.md](CATALOG_AND_HISTORY_API.md). Applications serialize
use of one handle and its instances; separate handles may transact concurrently.
Closing a logical handle retains reads but refuses mutation. Closing its
storage invalidates its API objects. No hidden thread-local transaction is used.

## Settled Python choices

History is explicitly per layer. Ordered parent precedence and an explicit
merge destination are required for multiple-parent handles. Derived lookup is
opt-in. These Python policy choices do not claim completed native-provider
conformance or silently change the C++ implementation.
