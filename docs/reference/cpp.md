# C++ packages and public interfaces

This page is generated from committed, pinned source snapshots.
The [source inventory](sources.md) identifies each exact revision; later
working-tree changes are outside this reference.

Source: [gyldan-core: include/gyldan/core/handle.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/handle.h); [gyldan-shared: include/gyldan/shared/storage.h](https://github.com/owebeeone/gyldan-shared/blob/83a2862e03fc913336276968fc8fe9f61f1f6477/include/gyldan/shared/storage.h).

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

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-base/blob/53c9dcec981e170aa08dbd3b53dd3b5beb290949/README.md).

- [gyldan/base/bytes.h](https://github.com/owebeeone/gyldan-base/blob/53c9dcec981e170aa08dbd3b53dd3b5beb290949/include/gyldan/base/bytes.h)
- [gyldan/base/error.h](https://github.com/owebeeone/gyldan-base/blob/53c9dcec981e170aa08dbd3b53dd3b5beb290949/include/gyldan/base/error.h)
- [gyldan/base/number.h](https://github.com/owebeeone/gyldan-base/blob/53c9dcec981e170aa08dbd3b53dd3b5beb290949/include/gyldan/base/number.h)
- [gyldan/base/uuid.h](https://github.com/owebeeone/gyldan-base/blob/53c9dcec981e170aa08dbd3b53dd3b5beb290949/include/gyldan/base/uuid.h)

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

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-query/blob/88161fc32c60a0a944f27cbdde1fef0d5344a919/README.md).

- [gyldan/query/condition.h](https://github.com/owebeeone/gyldan-query/blob/88161fc32c60a0a944f27cbdde1fef0d5344a919/include/gyldan/query/condition.h)
- [gyldan/query/executor.h](https://github.com/owebeeone/gyldan-query/blob/88161fc32c60a0a944f27cbdde1fef0d5344a919/include/gyldan/query/executor.h)
- [gyldan/query/query.h](https://github.com/owebeeone/gyldan-query/blob/88161fc32c60a0a944f27cbdde1fef0d5344a919/include/gyldan/query/query.h)
- [gyldan/query/query_planner.h](https://github.com/owebeeone/gyldan-query/blob/88161fc32c60a0a944f27cbdde1fef0d5344a919/include/gyldan/query/query_planner.h)

## gyldan-store

Store contracts, stored references, leases and bindings.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-store/blob/45d14a610dafcb2480515f02e972f84be58a94b6/dev-docs/API.md).

- [gyldan/store/concepts.h](https://github.com/owebeeone/gyldan-store/blob/45d14a610dafcb2480515f02e972f84be58a94b6/include/gyldan/store/concepts.h)
- [gyldan/store/reference.h](https://github.com/owebeeone/gyldan-store/blob/45d14a610dafcb2480515f02e972f84be58a94b6/include/gyldan/store/reference.h)
- [gyldan/store/store.h](https://github.com/owebeeone/gyldan-store/blob/45d14a610dafcb2480515f02e972f84be58a94b6/include/gyldan/store/store.h)

## gyldan-radix-map

Persistent copy-on-write map over numeric IDs.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-radix-map/blob/20e5c2f3018ff41c6edf0ec8b463333126ffcdce/dev-docs/API.md).

- [gyldan/radix_map/radix_map.h](https://github.com/owebeeone/gyldan-radix-map/blob/20e5c2f3018ff41c6edf0ec8b463333126ffcdce/include/gyldan/radix_map/radix_map.h)
- [gyldan/radix_map/types.h](https://github.com/owebeeone/gyldan-radix-map/blob/20e5c2f3018ff41c6edf0ec8b463333126ffcdce/include/gyldan/radix_map/types.h)

## gyldan-object-table

Stable object IDs and transaction-relative object resolution.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-object-table/blob/f4e8dfb73dbe624a2651cdbc036bbd765751e9c2/dev-docs/API.md).

- [gyldan/object_table/identity.h](https://github.com/owebeeone/gyldan-object-table/blob/f4e8dfb73dbe624a2651cdbc036bbd765751e9c2/include/gyldan/object_table/identity.h)
- [gyldan/object_table/reference.h](https://github.com/owebeeone/gyldan-object-table/blob/f4e8dfb73dbe624a2651cdbc036bbd765751e9c2/include/gyldan/object_table/reference.h)
- [gyldan/object_table/table_store.h](https://github.com/owebeeone/gyldan-object-table/blob/f4e8dfb73dbe624a2651cdbc036bbd765751e9c2/include/gyldan/object_table/table_store.h)

## gyldan-bplus-tree

Persistent ordered tree, interning and configurable bindings.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/26985a9f43c3328cca7839af0489c274da923e63/dev-docs/API.md).

- [gyldan/bplus_tree/binding.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/26985a9f43c3328cca7839af0489c274da923e63/include/gyldan/bplus_tree/binding.h)
- [gyldan/bplus_tree/bplus_tree.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/26985a9f43c3328cca7839af0489c274da923e63/include/gyldan/bplus_tree/bplus_tree.h)
- [gyldan/bplus_tree/intern_pool.h](https://github.com/owebeeone/gyldan-bplus-tree/blob/26985a9f43c3328cca7839af0489c274da923e63/include/gyldan/bplus_tree/intern_pool.h)

## gyldan-grow-list

Persistent append-oriented lists and histories.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-grow-list/blob/f9895f7a8b693210ac92549d468fac4e49bbb50c/dev-docs/API.md).

- [gyldan/grow_list/grow_history.h](https://github.com/owebeeone/gyldan-grow-list/blob/f9895f7a8b693210ac92549d468fac4e49bbb50c/include/gyldan/grow_list/grow_history.h)
- [gyldan/grow_list/grow_list.h](https://github.com/owebeeone/gyldan-grow-list/blob/f9895f7a8b693210ac92549d468fac4e49bbb50c/include/gyldan/grow_list/grow_list.h)
- [gyldan/grow_list/radix_slots.h](https://github.com/owebeeone/gyldan-grow-list/blob/f9895f7a8b693210ac92549d468fac4e49bbb50c/include/gyldan/grow_list/radix_slots.h)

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

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-files/blob/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74/dev-docs/API.md).

- [gyldan/files/basic_file.h](https://github.com/owebeeone/gyldan-files/blob/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74/include/gyldan/files/basic_file.h)
- [gyldan/files/basic_folder.h](https://github.com/owebeeone/gyldan-files/blob/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74/include/gyldan/files/basic_folder.h)
- [gyldan/files/files.h](https://github.com/owebeeone/gyldan-files/blob/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74/include/gyldan/files/files.h)
- [gyldan/files/types.h](https://github.com/owebeeone/gyldan-files/blob/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74/include/gyldan/files/types.h)

## gyldan-catalog

Common file headers, inventory, naming and publication.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-catalog/blob/04816e6301950a99e658d45168c12d7d50e781e1/dev-docs/API.md).

- [gyldan/catalog/catalog.h](https://github.com/owebeeone/gyldan-catalog/blob/04816e6301950a99e658d45168c12d7d50e781e1/include/gyldan/catalog/catalog.h)
- [gyldan/catalog/header.h](https://github.com/owebeeone/gyldan-catalog/blob/04816e6301950a99e658d45168c12d7d50e781e1/include/gyldan/catalog/header.h)
- [gyldan/catalog/inventory.h](https://github.com/owebeeone/gyldan-catalog/blob/04816e6301950a99e658d45168c12d7d50e781e1/include/gyldan/catalog/inventory.h)
- [gyldan/catalog/types.h](https://github.com/owebeeone/gyldan-catalog/blob/04816e6301950a99e658d45168c12d7d50e781e1/include/gyldan/catalog/types.h)

## gyldan-journal

Native journal framing, writers, readers and recovery.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-journal/blob/a448acb4ef589ab84107519b6c6dd6729bf4f934/dev-docs/API.md).

- [gyldan/journal/checkpoint.h](https://github.com/owebeeone/gyldan-journal/blob/a448acb4ef589ab84107519b6c6dd6729bf4f934/include/gyldan/journal/checkpoint.h)
- [gyldan/journal/journal.h](https://github.com/owebeeone/gyldan-journal/blob/a448acb4ef589ab84107519b6c6dd6729bf4f934/include/gyldan/journal/journal.h)
- [gyldan/journal/reader.h](https://github.com/owebeeone/gyldan-journal/blob/a448acb4ef589ab84107519b6c6dd6729bf4f934/include/gyldan/journal/reader.h)
- [gyldan/journal/types.h](https://github.com/owebeeone/gyldan-journal/blob/a448acb4ef589ab84107519b6c6dd6729bf4f934/include/gyldan/journal/types.h)
- [gyldan/journal/writer.h](https://github.com/owebeeone/gyldan-journal/blob/a448acb4ef589ab84107519b6c6dd6729bf4f934/include/gyldan/journal/writer.h)

## gyldan-mapped

Mapped segment provider, transaction heads, seals and replacement.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-mapped/blob/fd40089a8021dfe70cb1ae769702441c6da37a6b/dev-docs/API.md).

- [gyldan/mapped/checkpoint_origin.h](https://github.com/owebeeone/gyldan-mapped/blob/fd40089a8021dfe70cb1ae769702441c6da37a6b/include/gyldan/mapped/checkpoint_origin.h)
- [gyldan/mapped/mapped.h](https://github.com/owebeeone/gyldan-mapped/blob/fd40089a8021dfe70cb1ae769702441c6da37a6b/include/gyldan/mapped/mapped.h)
- [gyldan/mapped/physical_recovery.h](https://github.com/owebeeone/gyldan-mapped/blob/fd40089a8021dfe70cb1ae769702441c6da37a6b/include/gyldan/mapped/physical_recovery.h)
- [gyldan/mapped/root_codec.h](https://github.com/owebeeone/gyldan-mapped/blob/fd40089a8021dfe70cb1ae769702441c6da37a6b/include/gyldan/mapped/root_codec.h)
- [gyldan/mapped/types.h](https://github.com/owebeeone/gyldan-mapped/blob/fd40089a8021dfe70cb1ae769702441c6da37a6b/include/gyldan/mapped/types.h)

## gyldan-core

Model values, handles, provider interfaces and generated logical records.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/README.md).

- [gyldan/core/core.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/core.h)
- [gyldan/core/definition.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/definition.h)
- [gyldan/core/errors.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/errors.h)
- [gyldan/core/handle.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/handle.h)
- [gyldan/core/identities.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/identities.h)
- [gyldan/core/key.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/key.h)
- [gyldan/core/storage.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/storage.h)
- [gyldan/core/types.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/types.h)
- [gyldan/core/value.h](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/include/gyldan/core/value.h)

## gyldan-engine

One model implementation over supplied storage and services.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-engine/blob/ae256770567efad317964aee2c69011eadf9ebd2/README.md).

- [gyldan/engine/database.h](https://github.com/owebeeone/gyldan-engine/blob/ae256770567efad317964aee2c69011eadf9ebd2/include/gyldan/engine/database.h)
- [gyldan/engine/journal.h](https://github.com/owebeeone/gyldan-engine/blob/ae256770567efad317964aee2c69011eadf9ebd2/include/gyldan/engine/journal.h)
- [gyldan/engine/replay.h](https://github.com/owebeeone/gyldan-engine/blob/ae256770567efad317964aee2c69011eadf9ebd2/include/gyldan/engine/replay.h)
- [gyldan/engine/storage.h](https://github.com/owebeeone/gyldan-engine/blob/ae256770567efad317964aee2c69011eadf9ebd2/include/gyldan/engine/storage.h)

## gyldan-memory

Heap assembly and logical capture/replay of that Engine.

Owner's package guide: [README.md](https://github.com/owebeeone/gyldan-memory/blob/13085fcf308dfc1a213bddfdc36d5f7582015865/README.md).

- [gyldan/memory/memory.h](https://github.com/owebeeone/gyldan-memory/blob/13085fcf308dfc1a213bddfdc36d5f7582015865/include/gyldan/memory/memory.h)
- [gyldan/memory/services.h](https://github.com/owebeeone/gyldan-memory/blob/13085fcf308dfc1a213bddfdc36d5f7582015865/include/gyldan/memory/services.h)

## gyldan-shared

Native file-backed assembly, journal authority, recovery and logging.

Owner's interface contract: [dev-docs/API.md](https://github.com/owebeeone/gyldan-shared/blob/83a2862e03fc913336276968fc8fe9f61f1f6477/dev-docs/API.md).

- [gyldan/shared/database.h](https://github.com/owebeeone/gyldan-shared/blob/83a2862e03fc913336276968fc8fe9f61f1f6477/include/gyldan/shared/database.h)
- [gyldan/shared/logging.h](https://github.com/owebeeone/gyldan-shared/blob/83a2862e03fc913336276968fc8fe9f61f1f6477/include/gyldan/shared/logging.h)
- [gyldan/shared/shared.h](https://github.com/owebeeone/gyldan-shared/blob/83a2862e03fc913336276968fc8fe9f61f1f6477/include/gyldan/shared/shared.h)
- [gyldan/shared/storage.h](https://github.com/owebeeone/gyldan-shared/blob/83a2862e03fc913336276968fc8fe9f61f1f6477/include/gyldan/shared/storage.h)
- [gyldan/shared/types.h](https://github.com/owebeeone/gyldan-shared/blob/83a2862e03fc913336276968fc8fe9f61f1f6477/include/gyldan/shared/types.h)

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
