# gyldan-bplus-tree requirements

Status: 17 November 2026. Consolidated after the user's reference-key and
reserved-slot decisions. These replace the earlier copied-node and 32-byte
prefix requirements. [DESIGN.md](DESIGN.md) gives the algorithms and
[API.md](API.md) the proposed implementation interface.

## Scope and dependencies

An ordered unique-key B+ tree, a transactional canonical-key pool using the same
engine, and a prepared operation joining pool/index insertion. The generic core
uses gyldan-base/store and a substitutable allocator/slot binding. Radix-map is
a binding dependency, not a concrete type named by the generic algorithms.
Query, engine, object-table, generations and OS components are not core imports.

## Store and representation

- **BPT-1.** Template the tree over binding, key policy, value and capacity.
  References/IDs/contexts come from the supplied binding/store; name no concrete
  segment, generation or pointer implementation.
- **BPT-2.** The core and framework-independent binding contract require only
  base/store among Gyldan providers. Shared-pointer fixture tests need no mapped
  store. Explicit radix integration tests additionally require radix-map.
- **BPT-3.** Every accessing operation takes its snapshot or writer context.
  Changes require the open writer; publication remains the owner's operation.
- **BPT-4.** Nodes have immutable descriptors with distinct reserved IDs for all
  mutable fields. Field bindings, not descriptor bytes, are versioned. Branches
  and leaf links use supplied references; their target kind follows level.
- **BPT-5.** Owners keep the runtime root: top descriptor, height and count.
  Every mutation returns its resulting root for owner installation.
- **BPT-6.** Empty/root queries are pure runtime inspections. Equality compares
  top, height and count; copying a root does not create an independent tree.
- **BPT-7.** Zero-filled StoredRoot is empty. Loads/assignments are context-aware
  and use admitted stored fields and prepared owner writes.
- **BPT-8.** Stable key-policy/layout identities distinguish leaf/branch objects.
  Reject incompatible policy, capacity, kind, level or domain on access.
- **BPT-9.** Internal counts, heights, lengths, IDs and other numeric metadata
  are big-endian. Caller plain key/value bytes are preserved. Persist no native
  process pointers, byte-order marker, vtable or nontrivial node destructor.

## Behavior

- **BPT-10.** One value per policy-equivalent key, in policy order.
- **BPT-11.** Offer find, lower_bound, begin/next, traversal, size, insert/assign
  and erase, with named inserted/assigned and erased/absent outcomes.
- **BPT-12.** Scans descend once and then follow forward leaf links, without
  another root search for each leaf.
- **BPT-13.** Erase removes the key from the writer and later published states.
- **BPT-14.** Every retained published root/context pair continues to read its
  original contents through later changes.
- **BPT-15.** Merge fitting siblings deterministically; remove empty leaf paths,
  repair links and collapse unary roots. Current reachable shape shrinks.
  Non-root unary branches are allowed; physical reclamation is separate.
- **BPT-16.** End cursors refuse key/value/next with named at_end.
- **BPT-17.** Published cursors and key views live with their context. Writer
  cursors/views are invalidated by the next change to their tree. Reject
  temporary contexts and detect invalidation in checking bindings.
- **BPT-18.** Supply parents-first node inspection and root-to-target paths
  exposing keys/fences, references, levels and reserved positions for tests.
- **BPT-19.** lower_bound follows policy order, including descending fixed keys.

## Keys and values

- **BPT-20.** Key policies distinguish borrowed lookup probes, insertion inputs,
  stored representations and returned views. Comparison is probe-to-stored;
  descriptor/field moves use semantic captures.
- **BPT-21.** Supply fixed-key and unsigned byte-string policies. Byte strings
  include empty, embedded-zero/high-byte and arbitrarily long supported keys.
- **BPT-22.** Every variable-length key is one immutable key allocation with
  canonical kind/length metadata. Tree key positions contain its stored fixed
  reference, including for empty and short keys.
- **BPT-23.** Production ordering calls compare a lookup probe with a stored
  key through the supplied context. No semantic field decoding or numeric
  pointer-address ordering is used for byte keys.
- **BPT-24.** Values use Store HeldValue/held/read semantics: plain data and
  supported fixed/copied references of the supplied provider.
- **BPT-25.** Neither byte-key policy caches an inline prefix in tree nodes.
  Returning a key exposes the complete byte sequence.
- **BPT-26.** There is no InlineBytes parameter or 32-byte key threshold.
  Both byte-key tree instantiations compare full referenced bytes as needed.
- **BPT-27.** Persist reference values in their stored form; return runtime
  references. Present null/zero values are distinct from absent positions.
- **BPT-28.** Fixed comparators are stateless, constructed afresh, and default
  to ascending order. Comparator-equivalent keys identify one entry.
- **BPT-29.** Fixed caller keys need no default constructor.

## Cost, shape and determinism

- **BPT-30.** Ordinary edits do not copy or rewrite immutable node descriptors.
  They prepare the changed field bindings and resulting root/count.
- **BPT-31.** Splits/merges redistribute references and create the needed
  structure. Interned key payloads are never copied merely for a node change.
- **BPT-32.** Leaf-entry and branch-child capacities are independent compile-time
  policies; tests can select tiny odd/even capacities.
- **BPT-33.** The same operation/failure schedule and binding configuration
  produces deterministic ordered provider calls; no address-based choices.
- **BPT-34.** Byte-key comparisons may follow key references without a prefix
  gate. Successful comparisons allocate nothing; validate payloads when accessed.
- **BPT-35.** Replacement, shifting, splitting, merging and separator reuse do
  not reintern keys or duplicate their bytes.
- **BPT-36.** Batch related slot updates so shared radix paths are not copied
  independently per field. Test descriptor immutability and binding copies
  separately; ordinary replacement may still allocate a versioned value payload.

## Limits and damaged contents

- **BPT-40.** Independent trees never share mutable slots or descriptors.
  They intentionally may share canonical immutable key allocations.
- **BPT-41.** Keys, held keys and values obey base/store admissibility and
  eight-byte maximum alignment. Runtime handles are not persistent plain data.
- **BPT-42.** A key must fit one allocator object, including its metadata and
  alignment. Propagate the allocator's named too_large without visible changes;
  impose no independent arbitrary key-length limit.
- **BPT-43.** The fixed default is eight leaf entries and eight branch children.
  Reject fixed leaf capacity below two or fixed branch capacity below three at
  compile time. The runtime capacity uses the configured size for both leaf
  entries and branch separators. It admits sizes from two through the bound
  imposed by slot reservation and validates the selected size at every opened
  descriptor.
- **BPT-50.** Reject null/missing/malformed key targets, wrong kind, length or
  extent with shared named damage errors before unsafe byte access.
- **BPT-51.** Reject out-of-capacity counts, missing occupied bindings,
  zero-child reachable branches and malformed links. Non-root unary branches
  are valid; nonempty branch roots have at least two children.
- **BPT-52.** Reject root-part disagreements and invalid top level/layout.
  An emptied tree has the canonical null root, not an empty reachable node.

## Portable test suite

- **BPT-60.** Export GoogleTest model suites typed over worlds. Compare long
  seeded insert/replace/erase sequences with std::map and retain snapshots.
- **BPT-61.** Exported suites require only the declared allocator/binding and
  world begin/publish/abandon/latest operations, not diagnostics or counters.
  Exact allocation/corruption tests remain separate.

## Interning and coordinated changes

- **BPT-70.** Use one engine with direct/interning and canonical-reference
  adoption policies. Both use unsigned bytewise ordering, shorter prefix first.
- **BPT-71.** Interning receives an allocator, open writer, pool root and
  borrowed process-memory bytes. A miss allocates/copies exactly one key;
  a hit reuses its canonical reference.
- **BPT-72.** The pool stores that reference as its key and value initially.
  Target insertion adopts the same allocation. Pool insertion never recursively
  invokes interning.
- **BPT-73.** Both trees accept borrowed byte spans for lookup and lower_bound.
  Read-only probes/zigzag seek bounds never cause persistent interning.
- **BPT-74.** Pool and target updates share a domain and operation preparation
  boundary. Prepare both trees and owner root writes before any installation.
- **BPT-75.** On any preparation failure, both visible trees/roots and earlier
  successful writer work are unchanged. Same-transaction retries work.
- **BPT-76.** Publish affected roots and slot state in one transaction.
  Abandonment does not expose new keys or reuse invalid escaped handles.
- **BPT-77.** Pool scope is an allocator/publication domain; reject incompatible
  canonical handles. Do not introduce cross-domain sharing or a global mutable
  pool visible outside snapshots.
- **BPT-78.** Removing a target entry does not free its interned key. First-build
  retention lasts with its domain; eviction/reclamation are separate policies.
- **BPT-79.** Query receives complete borrowed keys for field-aware processing.
  Tree/pool byte comparison itself has no query/key-encoding dependency.

## Required acceptance

Test descriptor bytes/IDs across middle inserts and replacements; every split,
merge, unary path and empty/rebuild sequence; leaf-chain order after each erase;
every lower_bound and cursor-end case; strict/descending fixed comparisons;
reference values and nulls; complete large byte keys; root/facade round trips;
wrong-domain/expired/invalidated access; and deterministic traces.

Test all new-key hit/miss combinations and shared references between pool/target;
all joint failure points, after earlier successful operations in the writer;
a stored pool key not duplicated as the pool value or target key payload;
retained snapshots through failures/abandonment; and read-only query seek bounds.

Run allocator/slot conformance over the shared_ptr fixture and radix integration,
with real construction/destruction in the fixture. Persisted node restrictions
must stay unchanged. Run Debug/Release via GCI on the existing seven targets,
sanitizers, every public header, source rules and installed/multi-TU consumers.
See [VALIDATION.md](VALIDATION.md) for the executed coverage and remaining scope limits.

## Scope boundaries

The tree does not encode model values, execute queries, own publication or
implement OS storage/reclamation. UUID-to-model-object interning is separately
[deferred](../../dev-docs/UUID_INTERNING_FUTURE.md), not part of this build.
Forward leaf links remain the selected scan mechanism. Merge-only relaxed
occupancy and canonical empty roots settle the former underfull-node question.
No remaining 32-byte-prefix decision is needed.
