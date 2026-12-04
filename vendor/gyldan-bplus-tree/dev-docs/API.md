# B+ tree API and slot binding

Implemented 17 November 2026. Public headers are under
`include/gyldan/bplus_tree/`. [VALIDATION.md](VALIDATION.md) records the actual
platform runs; [DESIGN.md](DESIGN.md) describes the selected algorithms.

## Targets and headers

`gyldan::bplus_tree` is the header-only C++23 core and requires base/store.
`gyldan::bplus_tree_radix` additionally supplies radix-map integration.
For installed use, `find_package(gyldan-bplus-tree CONFIG REQUIRED)` imports
the core; add `COMPONENTS radix` to import the radix target. For a core-only
source build set `GYLDAN_BPLUS_TREE_RADIX=OFF` before `add_subdirectory`.

| Header | Responsibility |
| --- | --- |
| types.h | Typed quantities, capacities, outcomes and named errors |
| binding.h | Generic versioned slot binding and semantic held-value records |
| nodes.h | Immutable, address-free node descriptor layout |
| fixed_keys.h | Fixed plain keys, including keys without default constructors |
| reference_keys.h | Full immutable byte keys, canonical handles, direct/adopt policies |
| bplus_tree.h | Roots, cursors, reads, insert/split, erase/merge and inspection |
| intern_pool.h | Interning and joint pool/index preparation |
| radix_binding.h | Radix directory and persistent domain-state facade |
| testing/shared_binding.h | Independent shared_ptr directory and SharedStore allocator |
| testing/model.h | Exported GoogleTest typed world/model suite |

## Types and ownership

```cpp
template<class Binding, class KeyPolicy, class Value,
         class Capacity = StandardCapacity>
class BPlusTree;
```

Value must satisfy `store::HeldValue<Value, Binding::Store>`; its stored form
must be a store object with alignment at most eight bytes. Plain values are
captured without conversion. Runtime fixed/copied references are persisted
through their provider's stored codecs and returned as runtime references.
A present zero/null is distinct from an absent field or entry.

`StandardCapacity::leaf` and `::branch` are typed EntryCount constants of eight.
Custom capacity types have the same shape; minima are two leaf entries and three
branch children. `RuntimeCapacity` selects one tree type for every configured
node size. It uses `NodeOptions::node_size` as the maximum number of leaf
entries or branch separators. A branch can have one more child than separator.
The minimum node size is two. The slot ID representation bounds the maximum by
`NodeOptions::max_node_size`. A concrete store can impose tighter limits.

`Root` contains the top descriptor reference, Height and EntryCount. It offers
`is_empty()`, `height()`, `size()` and equality of those three parts. `empty()`
returns canonical null/zero/zero. Copying a root aliases one logical tree
across contexts; it does not create an independent tree. Runtime roots and
cursors are deliberately inadmissible as persistent objects.

An owner supplies a stable `TreeId` for each logical tree. Independent trees
must have different IDs and roots; snapshots of the same tree retain its ID.
All trees in one domain share the slot directory and reservation cursor.

## Bindings and contexts

`RadixBinding<S>` works over an AllocationStore, without requiring a copied
object table. `testing::SharedBinding` uses `store::testing::SharedStore` plus
an independent immutable shared_ptr map. It does not call the radix algorithm.
SharedStore performs real C++ construction and typed destruction; production
node restrictions remain unchanged.

`B::State` is the runtime directory root, next SlotId, runtime identity token
and allocation-domain marker. Copy it when capturing a published snapshot.
Keep a working State and corresponding tree roots private to the transaction;
install/publish them together, or discard all on abandonment. The library does
not silently restore caller-owned runtime State or Root variables on abandon.

Construct `B::Writer(transaction, working_state)` with an explicit transaction.
It contains the allocator context, so allocation does not use a global store.
`writer.tree(tree_id)` returns the tree-scoped working read view. One Writer
coordinates a domain's writes; do not interleave another writer/session over
that State. The allocator's transaction rules still apply.

`B::Reader<S::published>(published, captured_state, tree_id)` is the published
read context. Contexts and their allocator must outlive cursors, inspection
paths and borrowed key spans. Cursor factories and `path_to` reject temporary
contexts at compile time. Closed writer
access is refused by the provider. The writer tracks a separate mutation epoch
for each tree, including empty trees; unrelated tree edits do not invalidate a
cursor. The persistent marker prevents colliding slot IDs in another domain
from silently resolving a foreign root.

For a tree using `RuntimeCapacity`, bind the same node size to each context
that accesses it. Node descriptors persist and validate the capacities used
when they were allocated. The constructors reject invalid options immediately,
and a size mismatch when opening a descriptor is reported as damage.

```cpp
const bplus_tree::NodeOptions options{.node_size = 33};
Binding::Reader<View> reader(view, state, tree_id, options);
Binding::Writer writer(tx, state, options);
```

## Reads and inspection

```cpp
Tree::find(read, root, probe);        // optional<Value>
Tree::begin(read, root);              // Cursor<Context>
Tree::lower_bound(read, root, probe); // Cursor<Context>
Tree::for_each(read, root, visitor);  // visitor(key, value)
Tree::for_each_node(read, root, visitor);
Tree::path_to(read, root, probe);
```

Cursor provides `at_end()`, `key()`, `value()`, `key_reference()` and `next()`.
Byte keys are complete borrowed spans into immutable allocations, including
empty/short keys. A published key span remains valid after the cursor advances
or is destroyed, while the supplying allocation context remains live.
Writer cursors are checked against the tree epoch. Writer key spans must also
be treated as invalid after that tree changes; a raw span cannot police later
use. End access/next and invalidated cursor operations are named refusals.

Forward scans descend once and follow leaf links. Ordinary reads/comparisons
allocate no scratch containers. Inspection may allocate an explicit path.
Parents-first NodeView exposes `reference()`, `level()`, `count()`,
`first_slot()`, `key(SlotPosition)` and `child(SlotPosition)`.

## Key policies and interning

`FixedKeys<B, Key, Compare, Identity>` preserves plain Key bytes. Compare is
empty, default-constructible, freshly constructed, and must establish a strict
weak ordering. It defaults to `std::less<Key>`; custom persisted orderings
supply an Identity type with a distinct stable ObjectType::named value. No type-name hashing is used.

`DirectByteKeys<B>` accepts borrowed `KeyView` bytes for lookup and insertion.
`AdoptedByteKeys<B>` accepts a `CanonicalKey<B>` on insertion and borrowed bytes
for reads. Both use unsigned bytewise lexical ordering, shorter equal prefix
first. Neither has a prefix cache or a field decoder. Key admission creates
one allocation containing canonical kind/length words and the exact full bytes,
subject to the allocator's one-object limit including that header.

`InternPool<B, Capacity>` uses the same engine with direct keys and a reference
value. `Pool::intern(writer, pool_id, pool_root, bytes)` returns the existing
canonical handle or allocates once and inserts that reference as both key and
value. It never recursively interns. A handle pins its runtime domain identity
and validates admission, domain and allocation lifetime. A prepared handle is
usable inside its own session; it becomes generally usable on commit and is
refused if the session is dropped/failed or the allocation was abandoned.

For the usual operation:

```cpp
Pool::insert<Target>(writer, pool_id, pool_root,
                     target_id, target_root, bytes, value);
```

Target uses AdoptedByteKeys and the same binding. Pool and target preparation
share one slot batch; both runtime roots are assigned only after installation.
A miss creates one key allocation, which the pool and target share. A hit creates
no new key allocation. Removing a target entry does not remove the pool key.
Canonical storage is retained for the domain's lifetime; reclamation is separate.
Temporary query/zigzag bounds use find/lower_bound and never intern.

## Composable preparation and stored roots

`B::Mutation operation(writer)` supplies staged reads, checked contiguous
`reserve(ReservationCount)`, `get(SlotId)`, `set(SlotId, Ref)`, `clear(SlotId)`,
`prepared_state()`, failure state and commit. Unbound positions allocate no
value object. The radix directory implements clear with a null tombstone.

```cpp
auto admitted = Pool::prepare(operation, pool_id, pool_root, bytes);
auto changed = Target::prepare_insert(operation, target_id, target_root,
                                      admitted.key, value);
// Prepare every owner-root and domain-state write here.
std::move(operation).commit();
pool_root = admitted.root;
target_root = changed.root;
```

`Tree::prepare_erase` returns root plus Erasure. Convenience
`insert_or_assign(writer, owner, root, input, value)` and
`erase(writer, owner, root, probe)` open/finish a single-tree session.
Outcomes are Insertion::inserted/assigned and Erasure::erased/absent.
Direct pool admission uses the engine's `prepare_insert_reference` path,
which validates probe/reference agreement without allocating another key.

`insert_sorted(writer, owner, root, entries)` accepts a span of byte-key and
value pairs for a `DirectByteKeys` tree. It groups ascending inserts that fit in
one leaf. Assignments follow input order, and a descending key starts a new
group. The entire span installs in one mutation. An empty span leaves cursors
valid, and a successful nonempty span invalidates cursors on the affected tree.

A failed preparation invalidates the session and leaves visible slots, roots,
reservation cursor and earlier successful writer work unchanged. Unreachable
private allocations may remain. Discard plans after failure. Installation does
not allocate, compare or call user code; do not add fallible work after commit.

`Tree::StoredRoot` is zero-null, noncopyable stored reference/height/count fields.
Its `load(read)` validates the root; `prepare(context, writable_field, root)`
returns a token with `install() && noexcept`. Obtain a staged tree context using
`Tree::staged(operation, tree_id)` when preparing a newly changed root.

`RadixBinding::StoredState` similarly persists directory root, reservation
cursor and domain marker. `load(storage_view, runtime_identity)` restores State;
`prepare(transaction, writable_field, operation.prepared_state())` prepares its
installation. The owner retains the identity token for its allocation domain.
Prepare all StoredRoot/StoredState tokens before committing the session, then
install them without additional fallible work and publish the owner transaction.
Custom owner records with semantic fields opt into `store::MemberLayout`.

## Physical representation and limits

Descriptors reserve all mutable positions at creation: occupancy, next leaf,
keys/fences and values/children. ID ranges never change. Ordinary edits update
only slot bindings. Splits/merges add structure and redistribute references;
existing descriptors and key bytes are never copied by those edits.

The first binding stores field records as separate immutable allocations with
semantic stored codecs. Small metadata is currently a canonical held record,
not an inline tagged radix word. This is a correct baseline, not a measured
space optimum. Related writes still share one radix Batch and reuse owned paths.
SharedBinding's map-copy fixture is for correctness, not performance comparison.

Named local faults cover end/invalidation, foreign domains, exhausted IDs,
failed preparations and interleaving. Malformed reached targets, layout/counts,
key headers and required fields produce shared named Damaged errors. Allocation
and transaction refusals preserve provider categories. There is no durability,
segment rollover, recovery or reclamation claim without a production provider.
