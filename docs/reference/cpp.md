# C++ packages and public interfaces

This page is generated from committed, pinned source snapshots.
The [source inventory](sources.md) identifies each exact revision; later
working-tree changes are outside this reference.

Source: [gyldan-core: include/gyldan/core/handle.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/handle.h); [gyldan-shared: include/gyldan/shared/storage.h](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/include/gyldan/shared/storage.h).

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

## File region locks

`gyldan::files::LockOptions` selects a shared or exclusive hold on one byte
of a named lock file. The API uses the same options on Windows and POSIX.
The default constructor takes byte zero exclusively. This example holds
byte one shared and opens an existing file with read access.

```cpp
namespace f = gyldan::files;
namespace b = gyldan::base;

f::DiskLock::name_type key(folder, name);
f::DiskLock reader(key, f::LockOptions{
    .hold = f::LockHold::shared,
    .offset = b::ByteOffset::at(1),
    .access = f::FileAccess::read_only,
});
```

Acquisition returns immediately and throws `files::LockBusy` on contention.
Disjoint byte offsets are independent. Shared manages byte zero for
writable opens and byte one for format recovery. See
[recovery and backups](../operations/recovery-and-backups.md#normal-reopening).

## Runtime tree layouts

The native engine reads the layout from the working-copy root. A B+ binding
with `bplus_tree::RuntimeCapacity` takes `bplus_tree::NodeOptions{.node_size = 33}`
when constructing its reader or writer. For a runtime radix map, pass
`radix_map::NodeOptions{.node_size = 5}` to `RuntimeRadixMap::empty` or when
loading its stored root. The sizes remain fixed for the lifetime of that
working copy.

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

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-base/blob/853dc4d8866c7492646d7579c57c7adb612c845a/README.md).

- [gyldan/base/bytes.h](https://github.com/owebeeone/gyldan-base/blob/853dc4d8866c7492646d7579c57c7adb612c845a/include/gyldan/base/bytes.h)
- [gyldan/base/error.h](https://github.com/owebeeone/gyldan-base/blob/853dc4d8866c7492646d7579c57c7adb612c845a/include/gyldan/base/error.h)
- [gyldan/base/number.h](https://github.com/owebeeone/gyldan-base/blob/853dc4d8866c7492646d7579c57c7adb612c845a/include/gyldan/base/number.h)
- [gyldan/base/tree_layout.h](https://github.com/owebeeone/gyldan-base/blob/853dc4d8866c7492646d7579c57c7adb612c845a/include/gyldan/base/tree_layout.h)
- [gyldan/base/uuid.h](https://github.com/owebeeone/gyldan-base/blob/853dc4d8866c7492646d7579c57c7adb612c845a/include/gyldan/base/uuid.h)

## gyldan-bigint

Exact arbitrary-size integer values and interchange.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-bigint/blob/24aa96ee1f7c7046dbdef35d377d179f554b3dc0/README.md).

- [gyldan/bigint/bigint.h](https://github.com/owebeeone/gyldan-bigint/blob/24aa96ee1f7c7046dbdef35d377d179f554b3dc0/include/gyldan/bigint/bigint.h)
- [gyldan/bigint/errors.h](https://github.com/owebeeone/gyldan-bigint/blob/24aa96ee1f7c7046dbdef35d377d179f554b3dc0/include/gyldan/bigint/errors.h)

## gyldan-key-encoding

Ordered tuple bytes, field-aware comparison and range bounds.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-key-encoding/blob/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851/README.md).

- [gyldan/key_encoding/bounds.h](https://github.com/owebeeone/gyldan-key-encoding/blob/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851/include/gyldan/key_encoding/bounds.h)
- [gyldan/key_encoding/compare.h](https://github.com/owebeeone/gyldan-key-encoding/blob/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851/include/gyldan/key_encoding/compare.h)
- [gyldan/key_encoding/key_encoding.h](https://github.com/owebeeone/gyldan-key-encoding/blob/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851/include/gyldan/key_encoding/key_encoding.h)
- [gyldan/key_encoding/types.h](https://github.com/owebeeone/gyldan-key-encoding/blob/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851/include/gyldan/key_encoding/types.h)

## gyldan-query

Shared condition vocabulary, evaluation, planning and traversal.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-query/blob/f11ebf1112077221d76ea7b4ce0bfa2e029b08be/README.md).

- [gyldan/query/condition.h](https://github.com/owebeeone/gyldan-query/blob/f11ebf1112077221d76ea7b4ce0bfa2e029b08be/include/gyldan/query/condition.h)
- [gyldan/query/executor.h](https://github.com/owebeeone/gyldan-query/blob/f11ebf1112077221d76ea7b4ce0bfa2e029b08be/include/gyldan/query/executor.h)
- [gyldan/query/query.h](https://github.com/owebeeone/gyldan-query/blob/f11ebf1112077221d76ea7b4ce0bfa2e029b08be/include/gyldan/query/query.h)
- [gyldan/query/query_planner.h](https://github.com/owebeeone/gyldan-query/blob/f11ebf1112077221d76ea7b4ce0bfa2e029b08be/include/gyldan/query/query_planner.h)

## gyldan-store

Store contracts, stored references, leases and bindings.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-store/blob/8feaba2c21ff45c1cc0172b23dd47711f1226af0/dev-docs/API.md).

- [gyldan/store/concepts.h](https://github.com/owebeeone/gyldan-store/blob/8feaba2c21ff45c1cc0172b23dd47711f1226af0/include/gyldan/store/concepts.h)
- [gyldan/store/reference.h](https://github.com/owebeeone/gyldan-store/blob/8feaba2c21ff45c1cc0172b23dd47711f1226af0/include/gyldan/store/reference.h)
- [gyldan/store/store.h](https://github.com/owebeeone/gyldan-store/blob/8feaba2c21ff45c1cc0172b23dd47711f1226af0/include/gyldan/store/store.h)

## gyldan-radix-map

Persistent copy-on-write map over numeric IDs.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-radix-map/blob/5c0fd3a69e4de4c8cf36de55ed3705ec4a34e097/dev-docs/API.md).

- [gyldan/radix_map/radix_map.h](https://github.com/owebeeone/gyldan-radix-map/blob/5c0fd3a69e4de4c8cf36de55ed3705ec4a34e097/include/gyldan/radix_map/radix_map.h)
- [gyldan/radix_map/runtime_radix_map.h](https://github.com/owebeeone/gyldan-radix-map/blob/5c0fd3a69e4de4c8cf36de55ed3705ec4a34e097/include/gyldan/radix_map/runtime_radix_map.h)
- [gyldan/radix_map/types.h](https://github.com/owebeeone/gyldan-radix-map/blob/5c0fd3a69e4de4c8cf36de55ed3705ec4a34e097/include/gyldan/radix_map/types.h)

## gyldan-object-table

Stable object IDs and transaction-relative object resolution.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-object-table/blob/bfb89f245ac0618accea197162589bc68c79ade9/dev-docs/API.md).

- [gyldan/object_table/identity.h](https://github.com/owebeeone/gyldan-object-table/blob/bfb89f245ac0618accea197162589bc68c79ade9/include/gyldan/object_table/identity.h)
- [gyldan/object_table/reference.h](https://github.com/owebeeone/gyldan-object-table/blob/bfb89f245ac0618accea197162589bc68c79ade9/include/gyldan/object_table/reference.h)
- [gyldan/object_table/table_store.h](https://github.com/owebeeone/gyldan-object-table/blob/bfb89f245ac0618accea197162589bc68c79ade9/include/gyldan/object_table/table_store.h)

## gyldan-bplus-tree

Persistent ordered tree, interning and configurable bindings.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/da933eeab6c3ec2175bff7b30b3059547a54ad29/dev-docs/API.md).

- [gyldan/bplus_tree/binding.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/da933eeab6c3ec2175bff7b30b3059547a54ad29/include/gyldan/bplus_tree/binding.h)
- [gyldan/bplus_tree/bplus_tree.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/da933eeab6c3ec2175bff7b30b3059547a54ad29/include/gyldan/bplus_tree/bplus_tree.h)
- [gyldan/bplus_tree/intern_pool.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/da933eeab6c3ec2175bff7b30b3059547a54ad29/include/gyldan/bplus_tree/intern_pool.h)
- [gyldan/bplus_tree/types.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/da933eeab6c3ec2175bff7b30b3059547a54ad29/include/gyldan/bplus_tree/types.h)

## gyldan-grow-list

Persistent append-oriented lists and histories.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-grow-list/blob/4191430ed8ed3f115ebb7393810e1f362752ef8a/dev-docs/API.md).

- [gyldan/grow_list/grow_history.h](https://github.com/owebeeone/gyldan-grow-list/blob/4191430ed8ed3f115ebb7393810e1f362752ef8a/include/gyldan/grow_list/grow_history.h)
- [gyldan/grow_list/grow_list.h](https://github.com/owebeeone/gyldan-grow-list/blob/4191430ed8ed3f115ebb7393810e1f362752ef8a/include/gyldan/grow_list/grow_list.h)
- [gyldan/grow_list/radix_slots.h](https://github.com/owebeeone/gyldan-grow-list/blob/4191430ed8ed3f115ebb7393810e1f362752ef8a/include/gyldan/grow_list/radix_slots.h)

## gyldan-generations

Segment pointers, deterministic allocation and immutable snapshots.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-generations/blob/22d76c95ecee5357534fccdf6fe5b88d6508061e/dev-docs/API.md).

- [gyldan/generations/checkpoint.h](https://github.com/owebeeone/gyldan-generations/blob/22d76c95ecee5357534fccdf6fe5b88d6508061e/include/gyldan/generations/checkpoint.h)
- [gyldan/generations/generations.h](https://github.com/owebeeone/gyldan-generations/blob/22d76c95ecee5357534fccdf6fe5b88d6508061e/include/gyldan/generations/generations.h)
- [gyldan/generations/segment_pointer.h](https://github.com/owebeeone/gyldan-generations/blob/22d76c95ecee5357534fccdf6fe5b88d6508061e/include/gyldan/generations/segment_pointer.h)
- [gyldan/generations/segment_space.h](https://github.com/owebeeone/gyldan-generations/blob/22d76c95ecee5357534fccdf6fe5b88d6508061e/include/gyldan/generations/segment_space.h)
- [gyldan/generations/store.h](https://github.com/owebeeone/gyldan-generations/blob/22d76c95ecee5357534fccdf6fe5b88d6508061e/include/gyldan/generations/store.h)

## gyldan-files

File/mapping/locking/synchronization contracts and compiled OS adapters.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-files/blob/5736befbeffb6d99c47ecdc60205418ca596d2d2/dev-docs/API.md).

- [gyldan/files/basic_file.h](https://github.com/owebeeone/gyldan-files/blob/5736befbeffb6d99c47ecdc60205418ca596d2d2/include/gyldan/files/basic_file.h)
- [gyldan/files/basic_folder.h](https://github.com/owebeeone/gyldan-files/blob/5736befbeffb6d99c47ecdc60205418ca596d2d2/include/gyldan/files/basic_folder.h)
- [gyldan/files/files.h](https://github.com/owebeeone/gyldan-files/blob/5736befbeffb6d99c47ecdc60205418ca596d2d2/include/gyldan/files/files.h)
- [gyldan/files/types.h](https://github.com/owebeeone/gyldan-files/blob/5736befbeffb6d99c47ecdc60205418ca596d2d2/include/gyldan/files/types.h)

## gyldan-catalog

Common file headers, inventory, naming and publication.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-catalog/blob/006c256a12771c791600989a469281354ffaaaf0/dev-docs/API.md).

- [gyldan/catalog/catalog.h](https://github.com/owebeeone/gyldan-catalog/blob/006c256a12771c791600989a469281354ffaaaf0/include/gyldan/catalog/catalog.h)
- [gyldan/catalog/header.h](https://github.com/owebeeone/gyldan-catalog/blob/006c256a12771c791600989a469281354ffaaaf0/include/gyldan/catalog/header.h)
- [gyldan/catalog/inventory.h](https://github.com/owebeeone/gyldan-catalog/blob/006c256a12771c791600989a469281354ffaaaf0/include/gyldan/catalog/inventory.h)
- [gyldan/catalog/types.h](https://github.com/owebeeone/gyldan-catalog/blob/006c256a12771c791600989a469281354ffaaaf0/include/gyldan/catalog/types.h)

## gyldan-journal

Native journal framing, writers, readers and recovery.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-journal/blob/0246714c7103c3e3aaf59915e49e802a935f2af2/dev-docs/API.md).

- [gyldan/journal/checkpoint.h](https://github.com/owebeeone/gyldan-journal/blob/0246714c7103c3e3aaf59915e49e802a935f2af2/include/gyldan/journal/checkpoint.h)
- [gyldan/journal/journal.h](https://github.com/owebeeone/gyldan-journal/blob/0246714c7103c3e3aaf59915e49e802a935f2af2/include/gyldan/journal/journal.h)
- [gyldan/journal/reader.h](https://github.com/owebeeone/gyldan-journal/blob/0246714c7103c3e3aaf59915e49e802a935f2af2/include/gyldan/journal/reader.h)
- [gyldan/journal/types.h](https://github.com/owebeeone/gyldan-journal/blob/0246714c7103c3e3aaf59915e49e802a935f2af2/include/gyldan/journal/types.h)
- [gyldan/journal/writer.h](https://github.com/owebeeone/gyldan-journal/blob/0246714c7103c3e3aaf59915e49e802a935f2af2/include/gyldan/journal/writer.h)

## gyldan-mapped

Mapped segment provider, transaction heads, seals and replacement.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-mapped/blob/f253a42d4670614e0e962bc5f70ce868e30f917b/dev-docs/API.md).

- [gyldan/mapped/checkpoint_origin.h](https://github.com/owebeeone/gyldan-mapped/blob/f253a42d4670614e0e962bc5f70ce868e30f917b/include/gyldan/mapped/checkpoint_origin.h)
- [gyldan/mapped/mapped.h](https://github.com/owebeeone/gyldan-mapped/blob/f253a42d4670614e0e962bc5f70ce868e30f917b/include/gyldan/mapped/mapped.h)
- [gyldan/mapped/physical_recovery.h](https://github.com/owebeeone/gyldan-mapped/blob/f253a42d4670614e0e962bc5f70ce868e30f917b/include/gyldan/mapped/physical_recovery.h)
- [gyldan/mapped/root_codec.h](https://github.com/owebeeone/gyldan-mapped/blob/f253a42d4670614e0e962bc5f70ce868e30f917b/include/gyldan/mapped/root_codec.h)
- [gyldan/mapped/segment_header.h](https://github.com/owebeeone/gyldan-mapped/blob/f253a42d4670614e0e962bc5f70ce868e30f917b/include/gyldan/mapped/segment_header.h)
- [gyldan/mapped/types.h](https://github.com/owebeeone/gyldan-mapped/blob/f253a42d4670614e0e962bc5f70ce868e30f917b/include/gyldan/mapped/types.h)

## gyldan-core

Model values, handles, provider interfaces and generated logical records.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/README.md).

- [gyldan/core/core.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/core.h)
- [gyldan/core/definition.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/definition.h)
- [gyldan/core/errors.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/errors.h)
- [gyldan/core/handle.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/handle.h)
- [gyldan/core/identities.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/identities.h)
- [gyldan/core/key.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/key.h)
- [gyldan/core/storage.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/storage.h)
- [gyldan/core/types.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/types.h)
- [gyldan/core/value.h](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/include/gyldan/core/value.h)

## gyldan-engine

One model implementation over supplied storage and services.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-engine/blob/b25756cb5d991eaa3f3a186bf40036721caa4b0c/README.md).

- [gyldan/engine/database.h](https://github.com/owebeeone/gyldan-engine/blob/b25756cb5d991eaa3f3a186bf40036721caa4b0c/include/gyldan/engine/database.h)
- [gyldan/engine/journal.h](https://github.com/owebeeone/gyldan-engine/blob/b25756cb5d991eaa3f3a186bf40036721caa4b0c/include/gyldan/engine/journal.h)
- [gyldan/engine/replay.h](https://github.com/owebeeone/gyldan-engine/blob/b25756cb5d991eaa3f3a186bf40036721caa4b0c/include/gyldan/engine/replay.h)
- [gyldan/engine/storage.h](https://github.com/owebeeone/gyldan-engine/blob/b25756cb5d991eaa3f3a186bf40036721caa4b0c/include/gyldan/engine/storage.h)

## gyldan-memory

Heap assembly and logical capture/replay of that Engine.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-memory/blob/13085fcf308dfc1a213bddfdc36d5f7582015865/README.md).

- [gyldan/memory/memory.h](https://github.com/owebeeone/gyldan-memory/blob/13085fcf308dfc1a213bddfdc36d5f7582015865/include/gyldan/memory/memory.h)
- [gyldan/memory/services.h](https://github.com/owebeeone/gyldan-memory/blob/13085fcf308dfc1a213bddfdc36d5f7582015865/include/gyldan/memory/services.h)

## gyldan-shared

Native file-backed assembly, journal authority, recovery and logging.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/dev-docs/API.md).

- [gyldan/shared/authority.h](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/include/gyldan/shared/authority.h)
- [gyldan/shared/database.h](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/include/gyldan/shared/database.h)
- [gyldan/shared/logging.h](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/include/gyldan/shared/logging.h)
- [gyldan/shared/shared.h](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/include/gyldan/shared/shared.h)
- [gyldan/shared/storage.h](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/include/gyldan/shared/storage.h)
- [gyldan/shared/types.h](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/include/gyldan/shared/types.h)

## gyldan-log

Structured diagnostics with owned deferred capture and lazy contexts.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-log/blob/2029b923b3643fc619d207011a98edf04e2bdb0d/README.md).

- [gyldan/log/context.h](https://github.com/owebeeone/gyldan-log/blob/2029b923b3643fc619d207011a98edf04e2bdb0d/include/gyldan/log/context.h)
- [gyldan/log/record_builder.h](https://github.com/owebeeone/gyldan-log/blob/2029b923b3643fc619d207011a98edf04e2bdb0d/include/gyldan/log/record_builder.h)
- [gyldan/log/runtime.h](https://github.com/owebeeone/gyldan-log/blob/2029b923b3643fc619d207011a98edf04e2bdb0d/include/gyldan/log/runtime.h)
- [gyldan_log.h](https://github.com/owebeeone/gyldan-log/blob/2029b923b3643fc619d207011a98edf04e2bdb0d/include/gyldan_log.h)

## gyldan-testing

Reusable worlds, error assertions and allocation helpers.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-testing/blob/8269484e23f6838888372458a946cfa363d006d0/README.md).

- [gyldan/testing/allocation.h](https://github.com/owebeeone/gyldan-testing/blob/8269484e23f6838888372458a946cfa363d006d0/include/gyldan/testing/allocation.h)
- [gyldan/testing/reason.h](https://github.com/owebeeone/gyldan-testing/blob/8269484e23f6838888372458a946cfa363d006d0/include/gyldan/testing/reason.h)
- [gyldan/testing/worlds.h](https://github.com/owebeeone/gyldan-testing/blob/8269484e23f6838888372458a946cfa363d006d0/include/gyldan/testing/worlds.h)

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
