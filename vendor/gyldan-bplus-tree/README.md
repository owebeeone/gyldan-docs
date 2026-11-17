# gyldan-bplus-tree

Header-only C++23 B+ tree with immutable descriptors and versioned field slots.
Includes radix-map and shared_ptr test bindings, fixed/byte key policies,
transactional key interning and atomic preparation of pool/index changes.
There is no 32-byte prefix cache; complete immutable keys are shared by reference.

- [API and ownership](dev-docs/API.md)
- [Design](dev-docs/DESIGN.md)
- [Requirements](dev-docs/REQUIREMENTS.md)
- [Validation](dev-docs/VALIDATION.md)
- [Probe reuse assessment](dev-docs/PROBE_REVIEW.md)

Use `gyldan::bplus_tree` for the generic core (base/store only), or
`gyldan::bplus_tree_radix` for radix integration. Installed consumers request
`find_package(gyldan-bplus-tree CONFIG REQUIRED COMPONENTS radix)` for the latter.
A core-only source build sets `GYLDAN_BPLUS_TREE_RADIX=OFF`.

```cpp
#include <gyldan/bplus_tree/intern_pool.h>
#include <gyldan/bplus_tree/testing/shared_binding.h>

using namespace gyldan::bplus_tree;
using B = testing::SharedBinding; // RadixBinding<YourAllocationStore> also works
using Pool = InternPool<B>;
using Index = BPlusTree<B, AdoptedByteKeys<B>, std::uint64_t>;

B::Store store;
B::State working;
auto tx = store.begin();
B::Writer writer(tx, working);
Pool::Root pool;
Index::Root index;
const auto pool_id = TreeId::of(1), index_id = TreeId::of(2);
const std::array key{std::byte{0x66}, std::byte{0x6f}, std::byte{0x6f}};
Pool::insert<Index>(writer, pool_id, pool, index_id, index, key, 42);
const auto read = writer.tree(index_id);
auto value = Index::find(read, index, key); // borrowed probe, no interning
```

The owner publishes or abandons its transaction and matching working State/roots
together. See the API for published contexts and persistent root-holder tokens.
The shared_ptr fixture constructs/destroys real C++ objects; persistent node
restrictions remain unchanged. Query owns field-aware zigzag traversal and can
read full borrowed keys without making the tree depend on query/key-encoding.

Build with CMake 3.25+, a C++23 compiler, and installed dependencies or
`-DGYLDAN_DEPENDENCY_ROOT=/path/to/gyldan-wz`. Debug, Release and sanitizer presets
are provided. Tests use pinned GoogleTest and gyldan-testing source/header/
consumer checks. Run the configured compiler environments concurrently via GCI:

```console
gyldan-gci --repo gyldan-bplus-tree --dependency gyldan-base=gyldan-base --dependency gyldan-store=gyldan-store --dependency gyldan-radix-map=gyldan-radix-map --dependency gyldan-testing=gyldan-testing --platforms rpi,win11-x64-ntfs,win10-x64-ntfs,macos-arm,macos-x86,wsl-gcc,wsl-clang --parallel
```

UUID-to-model-object interning remains [future work](../dev-docs/UUID_INTERNING_FUTURE.md).
