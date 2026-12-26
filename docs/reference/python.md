# Python API

This page is generated from committed owner sources bundled with this site.
The [source inventory](sources.md) lists the bundled repositories; later
working-tree changes are outside this reference.

Source: [gyldan-python: src/gyldan/objects.py](https://github.com/owebeeone/gyldan-python/blob/main/src/gyldan/objects.py); [gyldan-core-py: src/gyldan_core/interfaces.py](https://github.com/owebeeone/gyldan-core-py/blob/main/src/gyldan_core/interfaces.py); [gyldan-shared-py: src/gyldan_shared/provider.py](https://github.com/owebeeone/gyldan-shared-py/blob/main/src/gyldan_shared/provider.py); [gyldan-shared-py: src/gyldan_shared/core_provider.py](https://github.com/owebeeone/gyldan-shared-py/blob/main/src/gyldan_shared/core_provider.py); [gyldan-shared-py: src/gyldan_shared/model.py](https://github.com/owebeeone/gyldan-shared-py/blob/main/src/gyldan_shared/model.py); [gyldan-shared-py: src/gyldan_shared/_logging.py](https://github.com/owebeeone/gyldan-shared-py/blob/main/src/gyldan_shared/_logging.py).

## Choose the interface

Use generated classes through `gyldan.ObjectHandle` for ordinary application
code. Core Py defines the provider contract; native Shared's `CoreHandle` now
implements it. Open a database session, then construct
`ObjectHandle(database.get_handle("main"))` for generated classes, queries,
transactions, folders and captured historical views.

For current alpha schema evolution, see the separate
[Python migration API](migrations.md) and
[migration tutorial](../tutorials/schema-migrations.md).

For current alpha graph selections, saved lenses and live updates, see
[Graph queries and watches](active-queries.md).

The bundled `gyldan_shared` source additionally exposes a lower-level scripting
subset using plain dictionaries and tagged values. Its signatures are recorded
later on this page so existing scripts and CLI behavior remain reproducible.
## YIDL-generated objects and Core Py contracts

Application examples lead with YIDL-generated Python classes, typed object
properties, collections and queries through `gyldan.ObjectHandle`. Native Shared
sessions now supply the complete first-build Core Py provider through
`ObjectHandle(database.get_handle("main"))`. The separate reference backend remains
useful when a tutorial explicitly selects `gyldan_testing.MemoryStorage`.

The captured native provider baseline is qualified; [source and evidence
details](sources.md) distinguish its 2,024 passing cases and expected Windows
creation skips from later Windows directory changes. The lower-level
NativeHandle scripting conveniences remain available through CoreHandle for
existing scripts and the CLI.

Owner source: [src/gyldan/objects.py](https://github.com/owebeeone/gyldan-python/blob/main/src/gyldan/objects.py).

### `ObjectHandle`

| Public member | Description |
| --- | --- |
| `get_version()` | See the owner contract for provider obligations and errors. |
| `in_transaction()` | See the owner contract for provider obligations and errors. |
| `commit()` | Commit the active attempt, including conversions staged by reads. |
| `rollback()` | Discard the active attempt, including conversions staged by reads. |
| `get(identity)` | See the owner contract for provider obligations and errors. |
| `get_concept(name)` | See the owner contract for provider obligations and errors. |
| `get_class(concept)` | See the owner contract for provider obligations and errors. |
| `create(concept, **properties)` | See the owner contract for provider obligations and errors. |
| `transaction()` | See the owner contract for provider obligations and errors. |
| `at(version)` | See the owner contract for provider obligations and errors. |
| `ancestor(id=None, *, path=None)` | See the owner contract for provider obligations and errors. |
| `branches()` | See the owner contract for provider obligations and errors. |
| `get_parent_ids()` | See the owner contract for provider obligations and errors. |
| `create_handle(mode=None, *, links=None, parents=(), bplus_node_size=14, radix_node_size=32)` | See the owner contract for provider obligations and errors. |
| `merge(*, parent=None)` | See the owner contract for provider obligations and errors. |
| `merge_to_parent(keys, *, parent=None)` | See the owner contract for provider obligations and errors. |
| `define(declaration, *, name=None)` | Apply a class declaration in the caller's transaction. |

Owner source: [src/gyldan_core/interfaces.py](https://github.com/owebeeone/gyldan-core-py/blob/main/src/gyldan_core/interfaces.py).

### `ConceptInstance`

| Public member | Description |
| --- | --- |
| `get_property_or(property_name: str, default=None)` | See the owner contract for provider obligations and errors. |
| `get_own_property_definitions()` | See the owner contract for provider obligations and errors. |
| `get_property_keys(property_name: str)` | See the owner contract for provider obligations and errors. |
| `remove_keyed_property(property_name: str, key: Key)` | See the owner contract for provider obligations and errors. |
| `get_handle()` | See the owner contract for provider obligations and errors. |
| `get_instance_id()` | See the owner contract for provider obligations and errors. |
| `get_concept_id()` | See the owner contract for provider obligations and errors. |
| `get_concept_name()` | See the owner contract for provider obligations and errors. |
| `get_property_definitions()` | See the owner contract for provider obligations and errors. |
| `get_property_definition(property_name: str)` | See the owner contract for provider obligations and errors. |
| `define_property(name: str, property_type: PropertyType, required: bool, default: PropertyValue \| None=None, *, validator: 'Rule \| None'=None)` | See the owner contract for provider obligations and errors. |
| `use_property(property_id: str)` | See the owner contract for provider obligations and errors. |
| `create_instance()` | See the owner contract for provider obligations and errors. |
| `get_concept_builder(concept_name: str)` | See the owner contract for provider obligations and errors. |
| `get_property(property_name: str)` | See the owner contract for provider obligations and errors. |
| `get_keyed_property(property_name: str, property_instance_id: Key)` | See the owner contract for provider obligations and errors. |
| `set_property(property_name: str, value: PropertyValue)` | See the owner contract for provider obligations and errors. |
| `set_keyed_property(property_name: str, property_instance_id: Key, value: PropertyValue)` | See the owner contract for provider obligations and errors. |
| `move_map_entry_to_end(property_name: str, key: Key, value: PropertyValue)` | See the owner contract for provider obligations and errors. |
| `remove_property(property_name: str)` | See the owner contract for provider obligations and errors. |

### `Handle`

| Public member | Description |
| --- | --- |
| `transaction_info()` | See the owner contract for provider obligations and errors. |
| `install_migrations()` | See the owner contract for provider obligations and errors. |
| `ensure_migrated(instance_id: str)` | See the owner contract for provider obligations and errors. |
| `run_migrations(concept_id: str)` | See the owner contract for provider obligations and errors. |
| `set_migration_runner(runner: 'MigrationRunner \| None')` | See the owner contract for provider obligations and errors. |
| `prepare_schema_change(proposal: 'MigrationProposal')` | See the owner contract for provider obligations and errors. |
| `check_migrations(prepared: 'PreparedMigration', report: 'Callable[[MigrationReportRow], bool]')` | See the owner contract for provider obligations and errors. |
| `stage_schema_change(expected_attempt: str, prepared: 'PreparedMigration', assessment: 'MigrationAssessment')` | See the owner contract for provider obligations and errors. |
| `database_identity()` | See the owner contract for provider obligations and errors. |
| `in_transaction()` | See the owner contract for provider obligations and errors. |
| `is_fixed()` | See the owner contract for provider obligations and errors. |
| `is_closed()` | See the owner contract for provider obligations and errors. |
| `concept_is_a(concept_id: str, ancestor_id: str)` | See the owner contract for provider obligations and errors. |
| `snapshot(*, committed: bool=False)` | See the owner contract for provider obligations and errors. |
| `describe_instance(instance_id: str)` | See the owner contract for provider obligations and errors. |
| `schema(concept_id: str)` | See the owner contract for provider obligations and errors. |
| `reading(instance_id: str, property_name: str, key: Key=None, *, cached: PropertyReading \| None=None, entries: bool=False, entry_order: str='canonical', committed: bool=False)` | See the owner contract for provider obligations and errors. |
| `get_id()` | See the owner contract for provider obligations and errors. |
| `get_version()` | See the owner contract for provider obligations and errors. |
| `close()` | See the owner contract for provider obligations and errors. |
| `get_instance(instance_id: str)` | See the owner contract for provider obligations and errors. |
| `get_concept(concept_name: str)` | See the owner contract for provider obligations and errors. |
| `get_concept_instance(concept_name: str, instance_id: str, *, include_derived: bool=False)` | See the owner contract for provider obligations and errors. |
| `instances_of(concept_id: str)` | See the owner contract for provider obligations and errors. |
| `find(concept_id: str, condition: Condition, *, order: tuple[SortTerm, ...]=())` | See the owner contract for provider obligations and errors. |
| `get_store_property(property_name: str)` | See the owner contract for provider obligations and errors. |
| `set_store_property(property_name: str, value: PropertyValue)` | See the owner contract for provider obligations and errors. |
| `set_keyed_store_property(property_name: str, key: Key, value: PropertyValue)` | See the owner contract for provider obligations and errors. |
| `get_keyed_property(property_name: str, property_instance_id: Key)` | See the owner contract for provider obligations and errors. |
| `start_transaction()` | See the owner contract for provider obligations and errors. |
| `commit()` | See the owner contract for provider obligations and errors. |
| `rollback()` | See the owner contract for provider obligations and errors. |
| `at(version: Version \| int)` | See the owner contract for provider obligations and errors. |
| `ancestor(id: str \| None=None, *, path: tuple[str, ...] \| None=None)` | See the owner contract for provider obligations and errors. |
| `branches()` | See the owner contract for provider obligations and errors. |
| `record_at(instance_id: str, version: Version \| int)` | See the owner contract for provider obligations and errors. |
| `previous(instance_id: str, *, layer_uuid: str \| None=None, path: tuple[str, ...] \| None=None)` | See the owner contract for provider obligations and errors. |
| `last_change_number(instance_id: str, *, layer_uuid: str \| None=None, path: tuple[str, ...] \| None=None)` | See the owner contract for provider obligations and errors. |
| `history(instance_id: str, *, layer_uuid: str \| None=None, path: tuple[str, ...] \| None=None)` | See the owner contract for provider obligations and errors. |
| `changed_properties(change: LayerChange)` | See the owner contract for provider obligations and errors. |
| `created_instances(change: LayerChange)` | Instances created by one change, sorted, including any with no slot set. |
| `last_property_change(property: PropertyKey, *, layer_uuid: str \| None=None, path: tuple[str, ...] \| None=None)` | See the owner contract for provider obligations and errors. |
| `get_parent_ids()` | See the owner contract for provider obligations and errors. |
| `iterator()` | See the owner contract for provider obligations and errors. |
| `iterator_for(properties: set[PropertyKey], *, layer_uuid: str \| None=None, path: tuple[str, ...] \| None=None)` | See the owner contract for provider obligations and errors. |
| `create_handle(mode: HandleEnum \| None=None, *, parents: tuple['Handle', ...]=(), links: tuple[tuple['Handle', HandleEnum], ...] \| None=None, bplus_node_size: int=14, radix_node_size: int=32)` | See the owner contract for provider obligations and errors. |
| `merge(*, parent: 'Handle \| None'=None)` | See the owner contract for provider obligations and errors. |
| `merge_to_parent(keys: set[PropertyKey] \| AllKeysEnum, *, parent: 'Handle \| None'=None)` | See the owner contract for provider obligations and errors. |

### `StorageIf`

| Public member | Description |
| --- | --- |
| `logging_control()` | Optional LoggingControl, or None for providers without native logging. |
| `database_id()` | See the owner contract for provider obligations and errors. |
| `is_read_only()` | See the owner contract for provider obligations and errors. |
| `database_identity()` | See the owner contract for provider obligations and errors. |
| `close()` | See the owner contract for provider obligations and errors. |
| `is_closed()` | See the owner contract for provider obligations and errors. |
| `get_handle(key: str)` | See the owner contract for provider obligations and errors. |
| `transaction_outcome(handle_uuid: str, transaction_uuid: str)` | See the owner contract for provider obligations and errors. |

## Native Shared provider and session interfaces

`gyldan_shared.Catalog` opens real file-backed databases. In the bundled source,
`NativeDatabaseSession.get_handle()` returns `CoreHandle`, which implements the
Core Py handle protocol and retains NativeHandle's scripting conveniences.

## Catalog and session ownership

Use `Catalog(path).create(name)` once for a new database and
`Catalog(path).open(name=name)` for later sessions. Opening accepts a database
UUID, name or root-journal selector, with at most one selector supplied. Context
managers close sessions. Retaining a handle keeps its Python database wrapper
alive, but explicit session close invalidates model access.

Native blocking operations release the GIL. The plugin owns the native database
and logging lifetimes; it does not substitute a memory provider. Creation follows
Files capabilities: the captured provider baseline has expected Windows creation
skips. Strict fresh Windows creation requires local NTFS and refuses ReFS and
unqualified routes by default. Local ReFS can opt in to best-effort creation; see
[Windows ReFS](../operations/windows-refs.md) and
[platform capabilities](../operations/platforms.md).

## `TreeLayout(*, bplus_node_size=14, radix_node_size=32)`

An immutable set of named node sizes for a fresh journal rebuild.
The B+ size counts keys, and the radix size counts slots. Values are integers
of at least two, subject to storage limits. Pass one layout as
`default_tree_layout` and use `replay_tree_layouts` for per-handle overrides.
See [rebuild with another layout](../operations/recovery-and-backups.md#rebuild-with-another-layout).

## `NativeDatabaseSession`

| Member | Contract |
| --- | --- |
| `database_id()` | Delegates to the native session/provider; native errors propagate. |
| `read_index_statistics()` | The engine read index of this open database. |
| `set_read_index(enabled: bool)` | Switch this open database's read index on or off. |
| `creation_warnings` | Diagnostics from this successful creation; empty on open. |
| `database_identity()` | Delegates to the native session/provider; native errors propagate. |
| `is_read_only()` | Delegates to the native session/provider; native errors propagate. |
| `handle_relationships()` | List registered handle IDs with ordered parents, starting at Main. |
| `delete_handle(identity: str, *, wait: float=0)` | Permanently delete one handle and its files. This cannot be undone. |
| `handle_state(identity: str)` | Return a handle's state, including after its files are gone. |
| `pending_deletions()` | Map each deleted handle whose files remain to its operation ID. |
| `unused_handles()` | List handles that have no children and that no session has open. |
| `transaction_outcome(handle_uuid, transaction_uuid)` | Delegates to the native session/provider; native errors propagate. |
| `get_handle(name='main')` | Obtain CoreHandle, a Core Py provider, by root label (default `main`) or an existing child UUID; pass it to ObjectHandle for generated classes. |
| `logging_control()` | Delegates to the native session/provider; native errors propagate. |
| `is_closed()` | Delegates to the native session/provider; native errors propagate. |
| `close()` | Delegates to the native session/provider; native errors propagate. |

### `open_database(path, *, database_id=None, name=None, root_journal=None, read_only=False, log_level=None, log_directory=None, default_tree_layout=None, replay_tree_layouts=None, max_decode_items=None, segment_size=None, max_pending_transactions=None, max_pending_record_bytes=None, max_decode_record_bytes=None, max_decode_string_bytes=None)`

Open real Shared storage; environment logging is applied before recovery.

GYLDAN_ENABLE_LOGS accepts a severity, a true value (warning), or a false
value (disabled). An explicit log_level overrides the environment.

For a fresh journal rebuild, default_tree_layout supplies a TreeLayout
for all handles. The optional replay_tree_layouts mapping overrides it for
individual handle UUIDs. segment_size supplies the capacity in bytes for
a rebuild from journals alone. Working copies retain their recorded sizes.

max_decode_items, max_decode_record_bytes, and max_decode_string_bytes
override the journal reader's per-document item and byte budgets during
open and recovery. Shared admits new writes under the default replay
budgets, regardless of these read settings.

max_pending_transactions and max_pending_record_bytes control journal
assembly limits for this session's reads and writes. The defaults are
1,000,000 pending transactions and 2 GiB of charged records.

### `create_database(path, name, *, log_level=None, log_directory=None, segment_size=None, bplus_node_size=14, radix_node_size=32, directory_durability='required', max_pending_transactions=None, max_pending_record_bytes=None)`

Create a database and apply the journal assembly limits to the new session.

## `Catalog`

| Member | Contract |
| --- | --- |
| `__init__(path)` | Delegates to the native session/provider; native errors propagate. |
| `databases()` | Delegates to the native session/provider; native errors propagate. |
| `create(name, *, directory_durability='required', **options)` | Delegates to the native session/provider; native errors propagate. |
| `open(database_id=None, **options)` | Delegates to the native session/provider; native errors propagate. |
| `open_changes(database_id, *, handle='main', include_initial=False, interval=1.0, notify=True, max_pending_transactions=None, max_pending_record_bytes=None)` | A change handle that wakes when `handle`'s committed view advances. |

## `CoreHandle`

The native implementation of the Core Py Handle interface. `database.get_handle(name="main")` returns this object. It additionally inherits the scripting helpers listed under NativeHandle.

| Member | Contract |
| --- | --- |
| `database_identity()` | Delegates to the native session/provider; native errors propagate. |
| `in_transaction()` | Delegates to the native session/provider; native errors propagate. |
| `is_fixed()` | Delegates to the native session/provider; native errors propagate. |
| `is_closed()` | Delegates to the native session/provider; native errors propagate. |
| `get_id()` | Delegates to the native session/provider; native errors propagate. |
| `get_version()` | Delegates to the native session/provider; native errors propagate. |
| `transaction_info()` | Delegates to the native session/provider; native errors propagate. |
| `install_migrations()` | Delegates to the native session/provider; native errors propagate. |
| `ensure_migrated(instance_id)` | Delegates to the native session/provider; native errors propagate. |
| `run_migrations(concept_id)` | Delegates to the native session/provider; native errors propagate. |
| `set_migration_runner(runner)` | Delegates to the native session/provider; native errors propagate. |
| `prepare_schema_change(proposal)` | Delegates to the native session/provider; native errors propagate. |
| `check_migrations(prepared, report)` | Delegates to the native session/provider; native errors propagate. |
| `stage_schema_change(expected_attempt, prepared, assessment)` | Delegates to the native session/provider; native errors propagate. |
| `close()` | Delegates to the native session/provider; native errors propagate. |
| `start_transaction()` | Try the handle's writer lock once. Raises WriterBusy if another transaction holds it. |
| `commit()` | Return this attempt's acknowledged change and update `last_commit`. |
| `rollback()` | Abandon the open transaction; does not delete earlier committed changes. |
| `at(version)` | Read-only historical view, not a destructive restore. |
| `snapshot(*, committed=False)` | Delegates to the native session/provider; native errors propagate. |
| `concept_is_a(concept_id, ancestor_id)` | Delegates to the native session/provider; native errors propagate. |
| `get_instance(instance_id)` | Delegates to the native session/provider; native errors propagate. |
| `get_concept(concept_name)` | Delegates to the native session/provider; native errors propagate. |
| `get_concept_instance(concept_name, instance_id, *, include_derived=False)` | Delegates to the native session/provider; native errors propagate. |
| `instances_of(concept_id)` | Delegates to the native session/provider; native errors propagate. |
| `find(concept_id, condition, *, order=())` | Delegates to the native session/provider; native errors propagate. |
| `read_committed_page(concept_id, condition, *, order, fields, after=None, limit=50, descending_identity=False)` | Read a scalar page from an already-authorized fixed committed snapshot. |
| `describe_instance(instance_id)` | Delegates to the native session/provider; native errors propagate. |
| `schema(concept_id)` | Delegates to the native session/provider; native errors propagate. |
| `reading(instance_id, property_name, key=None, *, cached=None, entries=False, entry_order='canonical', committed=False)` | Delegates to the native session/provider; native errors propagate. |
| `get_store_property(property_name)` | Delegates to the native session/provider; native errors propagate. |
| `get_keyed_property(property_name, property_instance_id)` | Delegates to the native session/provider; native errors propagate. |
| `set_store_property(property_name, value)` | Delegates to the native session/provider; native errors propagate. |
| `set_keyed_store_property(property_name, key, value)` | Delegates to the native session/provider; native errors propagate. |
| `get_parent_ids()` | Delegates to the native session/provider; native errors propagate. |
| `child_by_id(identity: str)` | Open one direct child with the same session and visibility as iterator(). |
| `iterator()` | Delegates to the native session/provider; native errors propagate. |
| `create_handle(mode=None, *, links=None, parents=(), bplus_node_size=14, radix_node_size=32)` | Delegates to the native session/provider; native errors propagate. |
| `audit_structure(scope=())` | Check structural bindings across the selected committed receivers. |
| `branches()` | Delegates to the native session/provider; native errors propagate. |
| `ancestor(id=None, *, path=None)` | Delegates to the native session/provider; native errors propagate. |
| `merge(*, parent=None)` | Delegates to the native session/provider; native errors propagate. |
| `merge_to_parent(keys, *, parent=None)` | Delegates to the native session/provider; native errors propagate. |
| `history(instance_id, *, layer_uuid=None, path=None)` | Delegates to the native session/provider; native errors propagate. |
| `last_change_number(instance_id, *, layer_uuid=None, path=None)` | Delegates to the native session/provider; native errors propagate. |
| `previous(instance_id, *, layer_uuid=None, path=None)` | Delegates to the native session/provider; native errors propagate. |
| `record_at(instance_id, version)` | Delegates to the native session/provider; native errors propagate. |
| `changed_properties(change)` | Delegates to the native session/provider; native errors propagate. |
| `created_instances(change)` | Delegates to the native session/provider; native errors propagate. |
| `last_property_change(property, *, layer_uuid=None, path=None)` | Delegates to the native session/provider; native errors propagate. |
| `iterator_for(properties, *, layer_uuid=None, path=None)` | Delegates to the native session/provider; native errors propagate. |

## `NativeInstance`

| Member | Contract |
| --- | --- |
| `get_handle()` | Return this instance's owning CoreHandle/view. |
| `get_instance_id()` | Delegates to the native session/provider; native errors propagate. |
| `get_concept_id()` | Delegates to the native session/provider; native errors propagate. |
| `get_concept_name()` | Delegates to the native session/provider; native errors propagate. |
| `get_property_definitions()` | Delegates to the native session/provider; native errors propagate. |
| `get_own_property_definitions()` | Delegates to the native session/provider; native errors propagate. |
| `get_property_definition(property_name)` | Delegates to the native session/provider; native errors propagate. |
| `define_property(name, property_type, required, default=None, *, validator=None)` | Delegates to the native session/provider; native errors propagate. |
| `use_property(property_id)` | Delegates to the native session/provider; native errors propagate. |
| `create_instance()` | Delegates to the native session/provider; native errors propagate. |
| `get_concept_builder(concept_name)` | Delegates to the native session/provider; native errors propagate. |
| `get_property_or(property_name, default=None)` | Delegates to the native session/provider; native errors propagate. |
| `get_property(property_name)` | Delegates to the native session/provider; native errors propagate. |
| `get_keyed_property(property_name, property_instance_id)` | Delegates to the native session/provider; native errors propagate. |
| `get_property_keys(property_name)` | Delegates to the native session/provider; native errors propagate. |
| `set_property(property_name, value)` | Delegates to the native session/provider; native errors propagate. |
| `set_keyed_property(property_name, property_instance_id, value)` | Delegates to the native session/provider; native errors propagate. |
| `move_map_entry_to_end(property_name, key, value)` | Delegates to the native session/provider; native errors propagate. |
| `remove_property(property_name)` | Delegates to the native session/provider; native errors propagate. |
| `remove_keyed_property(property_name, key)` | Delegates to the native session/provider; native errors propagate. |

## `NativeBuilder`

| Member | Contract |
| --- | --- |
| `get_concept_name()` | Delegates to the native session/provider; native errors propagate. |
| `set_property(property_name, value)` | Delegates to the native session/provider; native errors propagate. |
| `set_keyed_property(property_name, property_instance_id, value)` | Delegates to the native session/provider; native errors propagate. |
| `build()` | Delegates to the native session/provider; native errors propagate. |

## `NativeQueryCursor`

| Member | Contract |
| --- | --- |
| `__iter__()` | Delegates to the native session/provider; native errors propagate. |
| `metadata(instance)` | Delegates to the native session/provider; native errors propagate. |

## `NativeHandle`

These lower-level scripting conveniences are inherited by CoreHandle. Applications normally use generated objects through ObjectHandle. Do not construct a native capsule yourself. `last_commit` starts as `None` and records this wrapper's last successful commit acknowledgment.

| Member | Contract |
| --- | --- |
| `version` | Complete ancestry coordinates: `(handle_uuid, change_number)` pairs. |
| `change` | Current receiver-local committed change; a live view can advance after another writer commits. |
| `at(change)` | Read-only historical view, not a destructive restore. |
| `previous_change(before=None)` | Previous transaction in this handle, or `None` at the beginning. |
| `versions()` | Iterate receiver-local committed change numbers newest first. |
| `start_transaction()` | Try the handle's writer lock once. Raises WriterBusy if another transaction holds it. |
| `commit()` | Return this attempt's acknowledged change and update `last_commit`. |
| `rollback()` | Abandon the open transaction; does not delete earlier committed changes. |
| `transaction()` | Commit on normal body exit; attempt rollback on a body exception. Commit errors propagate. |
| `concept_id(name)` | Look up a concept by its visible name. |
| `create_record(concept, values=None)` | Create an instance with scalar initial values in an open transaction; return its UUID. |
| `set(instance, property_name, value, *, key=None)` | Assign a scalar value or a keyed entry in an open transaction. |
| `remove(instance, property_name, *, key=None)` | Remove a scalar/keyed value, not an entire instance. |
| `define_concept(name, properties=None, *, extends=())` | Create schema and attach definitions in an open transaction; return the concept UUID. |
| `record(identity)` | Read one record as `id`, `concept`, scalar `properties` and `keyed` entries. |
| `records(concept, *, offset=0, limit=None)` | Read a committed fixed snapshot, including inherited instances. Pagination currently scans identities. |
| `install_folders()` | One-time schema installation in an open transaction; conflicting names are refused. |
| `add_to_folder(folder, entry)` | Set a reference keyed by the entry UUID. Engine validates target inheritance. |
| `remove_from_folder(folder, entry)` | Remove membership; the referenced record remains. |

### `enable_logging(database, level='warning')`

Enable the database's native default directory and return its file path.

### `enable_logging_in(database, directory, level='warning')`

Create/select a log directory, retaining the root-journal-based filename.

### `set_log_level(database, level, *, category=None)`

Forward to the selected database's native logging control.

### `disable_logging(database)`

Drain/join the native worker; a subsequent enable may start another.

## Values, definitions and results

See [values and errors](values-errors.md) for JSON/Python transport. A record is
a plain dictionary: `id`, `concept`, `properties`, `keyed`. A keyed property maps
to an array of `{"key": ..., "value": ...}` entries so key kinds remain visible.
Schema shorthand such as `{"title": "string"}` creates an optional property;
use metadata such as `{"property_type": "string", "required": True}` when needed.
`target_concept` names a visible concept. Native validation remains authoritative.

`last_commit` is preferable when recording this wrapper's own successful change
for later reads. `change` describes the current live view and may advance.

## Logging

The public module-level logging functions accept a database/session, not a
filesystem path alone. Categories currently include `files`, `mapped`, `journal`
and `shared`. Explicit `log_level` overrides `GYLDAN_ENABLE_LOGS` at open/create.
Disable drains and joins; session close is terminal and idempotent. Diagnostic
logs are separate from logical replay journals and do not request durability
barriers. Keep the database open while using its model handles.
