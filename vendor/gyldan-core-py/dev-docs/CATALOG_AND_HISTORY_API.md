# Catalogue, history and layered-handle API

Status: implemented, 17 November 2026. This addition promotes PYC-11, PYC-32
and PYC-40 and settles the Python history and derived-lookup choices. It extends
[the object-layer API](OBJECT_LAYER_API.md). The public definitions are in
`gyldan_core.catalog` and `gyldan_core.interfaces`.

## Database folders

Applications receive a `DatabaseCatalog` bound to one directory by a provider.
Core Py defines its contract and selection rules; it performs no filesystem I/O.

```python
class DatabaseCatalog:
    def create(self, name: str, *, database_id: str | None = None) -> StorageIf: ...
    def databases(self) -> list[DatabaseInfo]: ...
    def open(self, database_id: str | None = None, *, name: str | None = None,
             root_journal: str | None = None, read_only: bool = False) -> StorageIf: ...
```

`DatabaseInfo` is immutable and contains `name`, `root_journal`, `database_id`
and a tuple of `DatabaseProblem(reason, files, names)` diagnostics. Damaged
inventory entries can have unavailable symbolic names. Listings preserve
diagnostics instead of silently omitting an unavailable database.

Creation requires a portable symbolic database name: 1–64 ASCII lowercase
letters, digits, underscores or hyphens, starting and ending in a letter or
digit. Reserved Windows device names are refused. This is the DatabaseStem
grammar of gyldan-catalog. A root journal is named `name.jrnl`; its stem is
independent of the application-visible root handle label.

Opening permits at most one selector: database UUID, symbolic name, or root
journal filename. With no selector, exactly one logical database must exist.
No databases, several databases, duplicate root journals claiming one UUID,
conflicting selectors and a selected unavailable database produce named
`DatabaseRefused` errors. `select_database` applies these rules to a complete
inventory; it does not guess whether an arbitrary string is a UUID or name.
Duplicate roots are detected across the whole inventory, including when only
one of those filenames was explicitly selected.

A real folder provider must inventory every file's identifying headers on
every open, including explicit selection, and determine membership through
header UUID relationships. This does not imply replaying every journal or
auditing every body. Core Py supplies neither that scanner nor a disk format.

`StorageIf.database_id()` returns the persistent logical UUID.
`database_identity()` remains the opaque runtime membership token; identical
UUIDs in unrelated catalogues do not make their API objects interchangeable.
`is_read_only()` reports the session mode. A read-only session can open existing
handles and fixed views, but cannot create a root, write, close a logical
handle, create children or merge. Closing the storage session is always allowed.
Repeated opens of the same catalogue database share committed state and writer
guards but have independent session lifetime. Closing one does not close peers.

The test provider offers this exact API without files:

```python
from gyldan_testing import MemoryCatalog

folder = MemoryCatalog()
storage = folder.create("accounts")
main = storage.get_handle("main")  # The first request chooses the root label.
inventory = folder.databases()
reader = folder.open(name="accounts", read_only=True)
assert reader.database_id() == storage.database_id()
```

`MemoryCatalog.refuse(database_id, reason)` sets a diagnostic for subsequent
opens; retained sessions keep their captured state. Its `hold_writer(database_id,
handle_id)` context manager reserves one handle, identified by label or UUID.
Other handles remain writable. These are test setup seams, not methods of the
production `DatabaseCatalog` interface. A memory catalogue does not exercise
native directory scanning, persistence, rebuilding or interprocess locks.

## Explicit per-layer history

Local change numbers have no ordering across layers. Callers select the layer
with a keyword `layer_uuid`; omission always selects the receiving handle's own
layer. An ancestor's layer is never selected implicitly because the current
layer has no changes. Unreachable layers raise `NotThere("layer")`.

```python
handle.history(instance_id, layer_uuid=parent_uuid)  # tuple[LayerChange, ...]
handle.last_change_number(instance_id, layer_uuid=parent_uuid)
handle.previous(instance_id, layer_uuid=parent_uuid)
handle.iterator_for({property_key}, layer_uuid=parent_uuid)
handle.last_property_change(property_key, layer_uuid=parent_uuid)
handle.changed_properties(LayerChange(parent_uuid, number))
```

`history` contains committed changes touching that instance in ascending local
order. `last_change_number` raises `NotThere("change")` if this list is empty.
`previous` returns the instance at the penultimate touch, or `None` if there are
fewer than two touches. It is bound to a fixed handle for the selected layer,
with the ancestry recorded by that historical publication. `iterator_for`
returns the same kind of selected-layer fixed handles, once per matching local
change, oldest first. Pending edits create no history before publication.

`last_property_change` returns the last selected-layer slot event, including a
removal, or `None` for an untouched slot. `changed_properties` returns the typed
property keys written or removed in that exact publication, excluding instance
creation records without slot writes and excluding separate store-property
metadata. Results are deterministic by instance UUID, property name and key.
A fixed reader bounds every lookup by its captured coordinates; later events
cannot leak in. History queries do not apply schema defaults.

## Ordered parents and explicit merge destinations

`handle.create_handle(mode, parents=(other, ...))` creates a child whose first
parent is `handle`, followed by the supplied parents in order.
`get_parent_ids()` returns exactly those direct-parent UUIDs. All parents must
be live, writable, in the same runtime database and outside transactions.
Duplicate parents and foreign handles are refused before installation. Creating
a fresh node cannot introduce a lineage cycle.

Resolution is ordered depth first: the first parent's complete visible view
precedes the next parent's view; the child's own slots precede both. An explicit
removal in a higher-precedence view masks a lower-precedence value. Shared
ancestors appear once in `Version`. If two paths require different publications
of the same ancestor, the view is refused as `inconsistent_parent_versions`:
the existing unique-coordinate `Version` cannot faithfully represent both.
This check also applies when a live overlay subsequently captures its ancestry.
Overlays track current compatible parent views between operations and capture
them at transaction start. COW children retain the combined creation-time view.

With several direct parents, `merge(parent=destination)` and
`merge_to_parent(keys, parent=destination)` require a named direct parent.
Omission raises `NotAcceptable("merge_parent_required")`; no parent is silently
chosen. Single-parent calls retain the previous default. Publication changes
only the destination and returns its local change number. Existing dependency
closure and no-change rules remain in force. `iterator()` visits a handle DAG
depth first in child-creation order, emitting a shared descendant once.

## Additional reads and tests

`get_concept_instance(name, id, include_derived=True)` accepts instances of a
derived concept. The default remains exact concept membership.
`ConceptInstance.get_property_or(name, default=None)` is a raw scalar read:
absence returns the supplied object, without applying schema defaults; a
present typed null is returned as a `PropertyValue`. Invalid names, invalid
instances and provider errors still raise. `set_keyed_store_property(name,
key, value)` complements keyed store reads and preserves tagged-key distinctions.

Providers subclass `ModelCases`, `LayerCases` and `QueryCases` with a
`storage_factory` fixture. Folder providers additionally subclass `CatalogCases`
with a `catalog_factory` fixture. These classes live under
`gyldan_core.conformance` and never load during a normal runtime import.
Two seeded Query traces run 700 operations each over seven handles, with
simultaneously open transactions, both child modes, full/selected merges,
removals, live and fixed queries and property-history checks. An independent
slot model and independently constructed Python predicates verify results
after every operation, including huge integers, numeric precision boundaries,
typed nulls/references, NaN nonmatches and tagged entry keys.

Applications serialize operations on each handle and its instances; separate
handles may transact concurrently, with a nonblocking writer guard per unit.
No concurrent mutation of one Python facade is promised. Closing a logical
handle prevents mutation while retaining reads; closing its storage prevents
all later state access. These are distinct operations.

The C++ Core contract remains a semantic reference. Adoption of these new
Python-facing policies by native providers requires corresponding implementation
and conformance runs; this addition does not claim those are complete.

## Proven staging rollback errors

`StagingIOError(cause: OSError, handle_uuid: str, transaction_uuid: str)` is an
`OSError` with fixed `phase="staging"`, `known_noncommit=True` and
`reason="staging_io_failure"`. `cause` and exception chaining preserve the
original error; errno, strerror, filename/filename2 and available winerror are
retained. The identities name the affected handle and failed attempt. Native
bindings map Engine's `attempt_uuid()` to Python's `transaction_uuid`.

Use this type only for a staging I/O failure whose noncommit is established;
Engine's predicate is staging phase, I/O failure and refused durability.
Commit-write/sync failures, unknown outcomes and unrelated reads do not map to
it. Before raising, the provider restores the entire pinned transaction-start
view. Ending an explicit failed attempt reports the cause again and ends it;
the next transaction can use the same still-open session after internal writer
recovery. This type is a notification, not a request for the wrapper to repair
journal files or reconstruct the native view. See PYC-45 and CORE-149.
