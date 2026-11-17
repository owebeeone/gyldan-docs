# C++ packages and public interfaces

This page is generated from committed, pinned source snapshots.
The [source inventory](sources.md) identifies each exact revision; later
working-tree changes are outside this reference.

Source: [gyldan-core: include/gyldan/core/handle.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/handle.h); [gyldan-shared: include/gyldan/shared/storage.h](https://github.com/owebeeone/gyldan-shared/blob/13f2f4415bed089fb49765bb9c80490dad3705d3/include/gyldan/shared/storage.h).

Gyldan's C++ packages target C++23 and use CMake exported targets. Most
algorithm packages are header-only. Files owns compiled native adapters; Core
owns a compiled generated Taut foundation. The complete native system therefore
has compiled parts even though its public facades are largely templates.

## Consume installed packages

```cmake
cmake_minimum_required(VERSION 3.25)
project(my_gyldan_app LANGUAGES CXX)
find_package(gyldan-memory CONFIG REQUIRED)
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE gyldan::memory)
```

Use `gyldan-shared` / `gyldan::shared` for the native assembly. A source workspace
can supply sibling packages through `GYLDAN_DEPENDENCY_ROOT`; installed consumers
use `CMAKE_PREFIX_PATH`. Test support is separate from production dependencies.
Follow the selected package's build and provider requirements.

## Package index

| Package | Exported public alias(es) | Responsibility |
| --- | --- | --- |
| [gyldan-base](#gyldan-base) | `gyldan::base` | Semantic numbers, bytes, UUIDs, errors and checksums. |
| [gyldan-bigint](#gyldan-bigint) | `gyldan::bigint` | Exact arbitrary-size integer values and interchange. |
| [gyldan-key-encoding](#gyldan-key-encoding) | `gyldan::key_encoding` | Ordered tuple bytes, field-aware comparison and range bounds. |
| [gyldan-query](#gyldan-query) | `gyldan::query` | Shared condition vocabulary, evaluation, planning and traversal. |
| [gyldan-store](#gyldan-store) | `gyldan::store` | Store contracts, stored references, leases and bindings. |
| [gyldan-radix-map](#gyldan-radix-map) | `gyldan::radix_map` | Persistent copy-on-write map over numeric IDs. |
| [gyldan-object-table](#gyldan-object-table) | `gyldan::object_table` | Stable object IDs and transaction-relative object resolution. |
| [gyldan-bplus-tree](#gyldan-bplus-tree) | `gyldan::bplus_tree`, `gyldan::bplus_tree_radix` | Persistent ordered tree, interning and configurable bindings. |
| [gyldan-grow-list](#gyldan-grow-list) | `gyldan::grow_list` | Persistent append-oriented lists and histories. |
| [gyldan-generations](#gyldan-generations) | `gyldan::generations` | Segment pointers, deterministic allocation and immutable snapshots. |
| [gyldan-files](#gyldan-files) | `gyldan::files`, `gyldan::files_native` | File/mapping/locking/synchronization contracts and compiled OS adapters. |
| [gyldan-catalog](#gyldan-catalog) | `gyldan::catalog` | Common file headers, inventory, naming and publication. |
| [gyldan-journal](#gyldan-journal) | `gyldan::journal` | Native journal framing, writers, readers and recovery. |
| [gyldan-mapped](#gyldan-mapped) | `gyldan::mapped` | Mapped segment provider, transaction heads, seals and replacement. |
| [gyldan-core](#gyldan-core) | `gyldan::core` | Model values, handles, provider interfaces and generated logical records. |
| [gyldan-engine](#gyldan-engine) | `gyldan::engine` | One model implementation over supplied storage and services. |
| [gyldan-memory](#gyldan-memory) | `gyldan::memory` | Heap assembly and logical capture/replay of that Engine. |
| [gyldan-shared](#gyldan-shared) | `gyldan::shared` | Native file-backed assembly, journal authority, recovery and logging. |
| [gyldan-log](#gyldan-log) | `gyldan::log` | Structured diagnostics with owned deferred capture and lazy contexts. |
| [gyldan-testing](#gyldan-testing) | `gyldan::testing` | Reusable worlds, error assertions and allocation helpers. |

## gyldan-base

Semantic numbers, bytes, UUIDs, errors and checksums.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-base/blob/bd12d35cea59c3b86b67cde13e740fa346e6cf02/README.md).

- [gyldan/base/bytes.h](https://github.com/owebeeone/gyldan-base/blob/bd12d35cea59c3b86b67cde13e740fa346e6cf02/include/gyldan/base/bytes.h)
- [gyldan/base/error.h](https://github.com/owebeeone/gyldan-base/blob/bd12d35cea59c3b86b67cde13e740fa346e6cf02/include/gyldan/base/error.h)
- [gyldan/base/number.h](https://github.com/owebeeone/gyldan-base/blob/bd12d35cea59c3b86b67cde13e740fa346e6cf02/include/gyldan/base/number.h)
- [gyldan/base/uuid.h](https://github.com/owebeeone/gyldan-base/blob/bd12d35cea59c3b86b67cde13e740fa346e6cf02/include/gyldan/base/uuid.h)

## gyldan-bigint

Exact arbitrary-size integer values and interchange.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-bigint/blob/457cfb91f478bafc752de5c2983fbd026f5c7164/README.md).

- [gyldan/bigint/bigint.h](https://github.com/owebeeone/gyldan-bigint/blob/457cfb91f478bafc752de5c2983fbd026f5c7164/include/gyldan/bigint/bigint.h)
- [gyldan/bigint/errors.h](https://github.com/owebeeone/gyldan-bigint/blob/457cfb91f478bafc752de5c2983fbd026f5c7164/include/gyldan/bigint/errors.h)

## gyldan-key-encoding

Ordered tuple bytes, field-aware comparison and range bounds.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-key-encoding/blob/481c0e0b476b750ebfe2d14b95f6f68a0a4edb22/README.md).

- [gyldan/key_encoding/bounds.h](https://github.com/owebeeone/gyldan-key-encoding/blob/481c0e0b476b750ebfe2d14b95f6f68a0a4edb22/include/gyldan/key_encoding/bounds.h)
- [gyldan/key_encoding/compare.h](https://github.com/owebeeone/gyldan-key-encoding/blob/481c0e0b476b750ebfe2d14b95f6f68a0a4edb22/include/gyldan/key_encoding/compare.h)
- [gyldan/key_encoding/key_encoding.h](https://github.com/owebeeone/gyldan-key-encoding/blob/481c0e0b476b750ebfe2d14b95f6f68a0a4edb22/include/gyldan/key_encoding/key_encoding.h)
- [gyldan/key_encoding/types.h](https://github.com/owebeeone/gyldan-key-encoding/blob/481c0e0b476b750ebfe2d14b95f6f68a0a4edb22/include/gyldan/key_encoding/types.h)

## gyldan-query

Shared condition vocabulary, evaluation, planning and traversal.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-query/blob/a2c095e19a67364dc489c9af6f0380a69ea5e617/README.md).

- [gyldan/query/condition.h](https://github.com/owebeeone/gyldan-query/blob/a2c095e19a67364dc489c9af6f0380a69ea5e617/include/gyldan/query/condition.h)
- [gyldan/query/executor.h](https://github.com/owebeeone/gyldan-query/blob/a2c095e19a67364dc489c9af6f0380a69ea5e617/include/gyldan/query/executor.h)
- [gyldan/query/query.h](https://github.com/owebeeone/gyldan-query/blob/a2c095e19a67364dc489c9af6f0380a69ea5e617/include/gyldan/query/query.h)
- [gyldan/query/query_planner.h](https://github.com/owebeeone/gyldan-query/blob/a2c095e19a67364dc489c9af6f0380a69ea5e617/include/gyldan/query/query_planner.h)

## gyldan-store

Store contracts, stored references, leases and bindings.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-store/blob/cc7a9d06ba284de27148745a6ff050dee1fd902b/dev-docs/API.md).

- [gyldan/store/concepts.h](https://github.com/owebeeone/gyldan-store/blob/cc7a9d06ba284de27148745a6ff050dee1fd902b/include/gyldan/store/concepts.h)
- [gyldan/store/reference.h](https://github.com/owebeeone/gyldan-store/blob/cc7a9d06ba284de27148745a6ff050dee1fd902b/include/gyldan/store/reference.h)
- [gyldan/store/store.h](https://github.com/owebeeone/gyldan-store/blob/cc7a9d06ba284de27148745a6ff050dee1fd902b/include/gyldan/store/store.h)

## gyldan-radix-map

Persistent copy-on-write map over numeric IDs.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-radix-map/blob/54a4fd2c1ebf2daa3d915f7f12641b74d84c5db1/dev-docs/API.md).

- [gyldan/radix_map/radix_map.h](https://github.com/owebeeone/gyldan-radix-map/blob/54a4fd2c1ebf2daa3d915f7f12641b74d84c5db1/include/gyldan/radix_map/radix_map.h)
- [gyldan/radix_map/types.h](https://github.com/owebeeone/gyldan-radix-map/blob/54a4fd2c1ebf2daa3d915f7f12641b74d84c5db1/include/gyldan/radix_map/types.h)

## gyldan-object-table

Stable object IDs and transaction-relative object resolution.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-object-table/blob/d254be6f572be3b60a48fe539c85e1385a14e579/dev-docs/API.md).

- [gyldan/object_table/identity.h](https://github.com/owebeeone/gyldan-object-table/blob/d254be6f572be3b60a48fe539c85e1385a14e579/include/gyldan/object_table/identity.h)
- [gyldan/object_table/reference.h](https://github.com/owebeeone/gyldan-object-table/blob/d254be6f572be3b60a48fe539c85e1385a14e579/include/gyldan/object_table/reference.h)
- [gyldan/object_table/table_store.h](https://github.com/owebeeone/gyldan-object-table/blob/d254be6f572be3b60a48fe539c85e1385a14e579/include/gyldan/object_table/table_store.h)

## gyldan-bplus-tree

Persistent ordered tree, interning and configurable bindings.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/f73aa5cc821242d17f8a1a545abf062c98c5ce25/dev-docs/API.md).

- [gyldan/bplus_tree/binding.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/f73aa5cc821242d17f8a1a545abf062c98c5ce25/include/gyldan/bplus_tree/binding.h)
- [gyldan/bplus_tree/bplus_tree.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/f73aa5cc821242d17f8a1a545abf062c98c5ce25/include/gyldan/bplus_tree/bplus_tree.h)
- [gyldan/bplus_tree/intern_pool.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/f73aa5cc821242d17f8a1a545abf062c98c5ce25/include/gyldan/bplus_tree/intern_pool.h)

## gyldan-grow-list

Persistent append-oriented lists and histories.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-grow-list/blob/f91dc4d11560904c39796ba2257f8f88c9cd9585/dev-docs/API.md).

- [gyldan/grow_list/grow_history.h](https://github.com/owebeeone/gyldan-grow-list/blob/f91dc4d11560904c39796ba2257f8f88c9cd9585/include/gyldan/grow_list/grow_history.h)
- [gyldan/grow_list/grow_list.h](https://github.com/owebeeone/gyldan-grow-list/blob/f91dc4d11560904c39796ba2257f8f88c9cd9585/include/gyldan/grow_list/grow_list.h)
- [gyldan/grow_list/radix_slots.h](https://github.com/owebeeone/gyldan-grow-list/blob/f91dc4d11560904c39796ba2257f8f88c9cd9585/include/gyldan/grow_list/radix_slots.h)

## gyldan-generations

Segment pointers, deterministic allocation and immutable snapshots.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-generations/blob/9bea5e4c9dfd814995d63004e0a076f6920806c4/dev-docs/API.md).

- [gyldan/generations/checkpoint.h](https://github.com/owebeeone/gyldan-generations/blob/9bea5e4c9dfd814995d63004e0a076f6920806c4/include/gyldan/generations/checkpoint.h)
- [gyldan/generations/generations.h](https://github.com/owebeeone/gyldan-generations/blob/9bea5e4c9dfd814995d63004e0a076f6920806c4/include/gyldan/generations/generations.h)
- [gyldan/generations/segment_pointer.h](https://github.com/owebeeone/gyldan-generations/blob/9bea5e4c9dfd814995d63004e0a076f6920806c4/include/gyldan/generations/segment_pointer.h)
- [gyldan/generations/segment_space.h](https://github.com/owebeeone/gyldan-generations/blob/9bea5e4c9dfd814995d63004e0a076f6920806c4/include/gyldan/generations/segment_space.h)
- [gyldan/generations/store.h](https://github.com/owebeeone/gyldan-generations/blob/9bea5e4c9dfd814995d63004e0a076f6920806c4/include/gyldan/generations/store.h)

## gyldan-files

File/mapping/locking/synchronization contracts and compiled OS adapters.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-files/blob/468f27067023921fd6598538355acec081118505/dev-docs/API.md).

- [gyldan/files/basic_file.h](https://github.com/owebeeone/gyldan-files/blob/468f27067023921fd6598538355acec081118505/include/gyldan/files/basic_file.h)
- [gyldan/files/basic_folder.h](https://github.com/owebeeone/gyldan-files/blob/468f27067023921fd6598538355acec081118505/include/gyldan/files/basic_folder.h)
- [gyldan/files/files.h](https://github.com/owebeeone/gyldan-files/blob/468f27067023921fd6598538355acec081118505/include/gyldan/files/files.h)
- [gyldan/files/types.h](https://github.com/owebeeone/gyldan-files/blob/468f27067023921fd6598538355acec081118505/include/gyldan/files/types.h)

## gyldan-catalog

Common file headers, inventory, naming and publication.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-catalog/blob/3605ca9d299f643852c4c4d55df6a3d3e5c80e3b/dev-docs/API.md).

- [gyldan/catalog/catalog.h](https://github.com/owebeeone/gyldan-catalog/blob/3605ca9d299f643852c4c4d55df6a3d3e5c80e3b/include/gyldan/catalog/catalog.h)
- [gyldan/catalog/header.h](https://github.com/owebeeone/gyldan-catalog/blob/3605ca9d299f643852c4c4d55df6a3d3e5c80e3b/include/gyldan/catalog/header.h)
- [gyldan/catalog/inventory.h](https://github.com/owebeeone/gyldan-catalog/blob/3605ca9d299f643852c4c4d55df6a3d3e5c80e3b/include/gyldan/catalog/inventory.h)
- [gyldan/catalog/types.h](https://github.com/owebeeone/gyldan-catalog/blob/3605ca9d299f643852c4c4d55df6a3d3e5c80e3b/include/gyldan/catalog/types.h)

## gyldan-journal

Native journal framing, writers, readers and recovery.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-journal/blob/0c6ab2390effbc57cec51f282d864e6581b5a900/dev-docs/API.md).

- [gyldan/journal/checkpoint.h](https://github.com/owebeeone/gyldan-journal/blob/0c6ab2390effbc57cec51f282d864e6581b5a900/include/gyldan/journal/checkpoint.h)
- [gyldan/journal/journal.h](https://github.com/owebeeone/gyldan-journal/blob/0c6ab2390effbc57cec51f282d864e6581b5a900/include/gyldan/journal/journal.h)
- [gyldan/journal/reader.h](https://github.com/owebeeone/gyldan-journal/blob/0c6ab2390effbc57cec51f282d864e6581b5a900/include/gyldan/journal/reader.h)
- [gyldan/journal/types.h](https://github.com/owebeeone/gyldan-journal/blob/0c6ab2390effbc57cec51f282d864e6581b5a900/include/gyldan/journal/types.h)
- [gyldan/journal/writer.h](https://github.com/owebeeone/gyldan-journal/blob/0c6ab2390effbc57cec51f282d864e6581b5a900/include/gyldan/journal/writer.h)

## gyldan-mapped

Mapped segment provider, transaction heads, seals and replacement.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-mapped/blob/513f1e7fbb2ce9432571dc15b1b3ca7f80d24293/dev-docs/API.md).

- [gyldan/mapped/checkpoint_origin.h](https://github.com/owebeeone/gyldan-mapped/blob/513f1e7fbb2ce9432571dc15b1b3ca7f80d24293/include/gyldan/mapped/checkpoint_origin.h)
- [gyldan/mapped/mapped.h](https://github.com/owebeeone/gyldan-mapped/blob/513f1e7fbb2ce9432571dc15b1b3ca7f80d24293/include/gyldan/mapped/mapped.h)
- [gyldan/mapped/physical_recovery.h](https://github.com/owebeeone/gyldan-mapped/blob/513f1e7fbb2ce9432571dc15b1b3ca7f80d24293/include/gyldan/mapped/physical_recovery.h)
- [gyldan/mapped/root_codec.h](https://github.com/owebeeone/gyldan-mapped/blob/513f1e7fbb2ce9432571dc15b1b3ca7f80d24293/include/gyldan/mapped/root_codec.h)
- [gyldan/mapped/types.h](https://github.com/owebeeone/gyldan-mapped/blob/513f1e7fbb2ce9432571dc15b1b3ca7f80d24293/include/gyldan/mapped/types.h)

## gyldan-core

Model values, handles, provider interfaces and generated logical records.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/README.md).

- [gyldan/core/core.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/core.h)
- [gyldan/core/definition.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/definition.h)
- [gyldan/core/errors.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/errors.h)
- [gyldan/core/handle.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/handle.h)
- [gyldan/core/identities.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/identities.h)
- [gyldan/core/key.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/key.h)
- [gyldan/core/storage.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/storage.h)
- [gyldan/core/types.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/types.h)
- [gyldan/core/value.h](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/include/gyldan/core/value.h)

## gyldan-engine

One model implementation over supplied storage and services.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-engine/blob/5a3731af92186f3bbd0c3860aa57e118f71866e2/README.md).

- [gyldan/engine/database.h](https://github.com/owebeeone/gyldan-engine/blob/5a3731af92186f3bbd0c3860aa57e118f71866e2/include/gyldan/engine/database.h)
- [gyldan/engine/journal.h](https://github.com/owebeeone/gyldan-engine/blob/5a3731af92186f3bbd0c3860aa57e118f71866e2/include/gyldan/engine/journal.h)
- [gyldan/engine/replay.h](https://github.com/owebeeone/gyldan-engine/blob/5a3731af92186f3bbd0c3860aa57e118f71866e2/include/gyldan/engine/replay.h)
- [gyldan/engine/storage.h](https://github.com/owebeeone/gyldan-engine/blob/5a3731af92186f3bbd0c3860aa57e118f71866e2/include/gyldan/engine/storage.h)

## gyldan-memory

Heap assembly and logical capture/replay of that Engine.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-memory/blob/392b71885e3191185ff659a7427c2c5ffc58a472/README.md).

- [gyldan/memory/memory.h](https://github.com/owebeeone/gyldan-memory/blob/392b71885e3191185ff659a7427c2c5ffc58a472/include/gyldan/memory/memory.h)
- [gyldan/memory/services.h](https://github.com/owebeeone/gyldan-memory/blob/392b71885e3191185ff659a7427c2c5ffc58a472/include/gyldan/memory/services.h)

## gyldan-shared

Native file-backed assembly, journal authority, recovery and logging.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-shared/blob/13f2f4415bed089fb49765bb9c80490dad3705d3/dev-docs/API.md).

- [gyldan/shared/database.h](https://github.com/owebeeone/gyldan-shared/blob/13f2f4415bed089fb49765bb9c80490dad3705d3/include/gyldan/shared/database.h)
- [gyldan/shared/logging.h](https://github.com/owebeeone/gyldan-shared/blob/13f2f4415bed089fb49765bb9c80490dad3705d3/include/gyldan/shared/logging.h)
- [gyldan/shared/shared.h](https://github.com/owebeeone/gyldan-shared/blob/13f2f4415bed089fb49765bb9c80490dad3705d3/include/gyldan/shared/shared.h)
- [gyldan/shared/storage.h](https://github.com/owebeeone/gyldan-shared/blob/13f2f4415bed089fb49765bb9c80490dad3705d3/include/gyldan/shared/storage.h)
- [gyldan/shared/types.h](https://github.com/owebeeone/gyldan-shared/blob/13f2f4415bed089fb49765bb9c80490dad3705d3/include/gyldan/shared/types.h)

## gyldan-log

Structured diagnostics with owned deferred capture and lazy contexts.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-log/blob/a165d7f12d2ef4d052a1f438b78e7ec79514ac18/README.md).

- [gyldan/log/context.h](https://github.com/owebeeone/gyldan-log/blob/a165d7f12d2ef4d052a1f438b78e7ec79514ac18/include/gyldan/log/context.h)
- [gyldan/log/record_builder.h](https://github.com/owebeeone/gyldan-log/blob/a165d7f12d2ef4d052a1f438b78e7ec79514ac18/include/gyldan/log/record_builder.h)
- [gyldan/log/runtime.h](https://github.com/owebeeone/gyldan-log/blob/a165d7f12d2ef4d052a1f438b78e7ec79514ac18/include/gyldan/log/runtime.h)
- [gyldan_log.h](https://github.com/owebeeone/gyldan-log/blob/a165d7f12d2ef4d052a1f438b78e7ec79514ac18/include/gyldan_log.h)

## gyldan-testing

Reusable worlds, error assertions and allocation helpers.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-testing/blob/5e3f3ad7b133db968ceb0c5a52401e21f7ace643/README.md).

- [gyldan/testing/allocation.h](https://github.com/owebeeone/gyldan-testing/blob/5e3f3ad7b133db968ceb0c5a52401e21f7ace643/include/gyldan/testing/allocation.h)
- [gyldan/testing/reason.h](https://github.com/owebeeone/gyldan-testing/blob/5e3f3ad7b133db968ceb0c5a52401e21f7ace643/include/gyldan/testing/reason.h)
- [gyldan/testing/worlds.h](https://github.com/owebeeone/gyldan-testing/blob/5e3f3ad7b133db968ceb0c5a52401e21f7ace643/include/gyldan/testing/worlds.h)

## Core model lifetime and ownership

`core::Storage` obtains handles from a provider. Copies of `core::Handle` retain
provider state; a fixed handle pins a view, while a live handle follows its
provider's current view. `Version` contains ordered `(handle, change)` ancestry
coordinates. A change number alone is receiver-local and is not a database-wide
timestamp. Explicit session close and process/fork policy remain provider guards.

Reads and writes use that selected view. Transactions build private state and
publish a coherent root; earlier fixed views remain immutable. Refer to Core's
provider contract for exact operations, and Engine/Memory/Shared validation for
the concrete backend. Generic structure conformance is not physical durability
qualification. See [values and errors](values-errors.md).
