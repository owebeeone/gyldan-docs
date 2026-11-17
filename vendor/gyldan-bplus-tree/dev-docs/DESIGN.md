# B+ tree design

Status: 17 November 2026. Implemented design. See [VALIDATION.md](VALIDATION.md) for executed checks. This document replaces the earlier copied-node/inline-prefix
proposal. [REQUIREMENTS.md](REQUIREMENTS.md) defines the behavioral contract;
[API.md](API.md) defines the concrete interface and binding protocol.
[INTERNED_REFERENCE_KEYS.md](INTERNED_REFERENCE_KEYS.md) records the decisions.

## Selected architecture

Use one header-only C++23 B+ tree engine with policy instantiations for the
interning tree and ordinary indexes. Both use immutable node descriptors and
transactionally versioned field slots. Variable-length keys are immutable
allocations, referenced by both trees; there is no cached 32-byte prefix.

The generic engine owns routing, sorted positions, splits, erase/merge, leaf
links and cursors. It receives an allocator and a slot binding. It knows no
segment, mapped file, concrete radix map, database model or query language.
Base/store provide semantic quantities, stored-reference/value conventions,
allocation primitives and errors. The production radix binding is a separate
adapter; the shared_ptr test binding implements the same protocol.

The owner coordinates the interning root, target roots, shared slot-domain root,
ID allocation state and publication. There is one writer per publication domain.
One pool per independently allocated/published domain preserves that exclusion;
a cross-unit global pool is not introduced.

## Context and binding boundary

A read context pins the supplied allocator view and a slot-domain snapshot.
A write context identifies one open allocator transaction and its working slot
state. Reads through that writer see earlier successful operations. Neither
context fetches the latest published state implicitly.

The binding resolves stable SlotId values to typed logical values. Its mutation
session reserves distinct IDs, reads its own staged values, prepares changes
and installs them without throwing. On a radix backend all changes in one
session share one underlying batch/root; two independent batches based on an
old root must not overwrite one another.

An allocator creates immutable node/key/value allocations in the same admitted
domain. Its references use the supplied store's runtime/stored forms. References
and slot IDs are different concepts: a descriptor reference names immutable
physical storage; a SlotId names a versioned field binding.

The current SharedStore is allocation-only. Add a snapshot-capable slot binding
above it, rather than assuming it already provides copied nodes. This design
does not require a CopyingStore facade or a second copied-object directory for
B+ descriptors. A radix-backed binding can operate directly over allocation.
Reuse an existing production slot/ID directory when integrating; do not silently
stack a second one. No compatibility run is claimed for an unwritten adapter.

## Immutable descriptors and mutable fields

A leaf descriptor fixes its kind, policy/layout identity, capacity and reserved
positions. It provides IDs for each key and value position, its count and its
forward link. A branch similarly provides IDs for child references, separators
and its child count. Every reserved position has a distinct stable ID.

IDs may be encoded as a contiguous reservation base plus checked offsets.
This avoids requiring an explicit array of every ID; it does not change their
identity or allocate values for unused positions. Allocation/offset arithmetic
must refuse overflow before anything becomes visible.

Mutable values live in the slot binding, not in descriptor bytes:
- key references or the fixed-key policy's held representation;
- values, using Store HeldValue semantics;
- branch child references and routing fences;
- leaf occupancy, branch child count and next-leaf link.

Occupied positions must have valid key/value/child bindings. An absent key/value
binding is distinct from a present zero or null value. Unused suffix positions
are absent. A null/absent forward link denotes the scan end. The binding must
specify this normalization and diagnose missing required bindings.

A small value may fit directly in the binding's slot representation. A larger
or structured held value may need a typed immutable payload. No promise of
allocation-free replacement follows merely from descriptor immutability.

Ordinary edits change bindings without copying the descriptor. Inserting in
the middle shifts key/value bindings among fixed positions; the IDs themselves
do not shift. Field copies are semantic, never raw copies of runtime pointers.

Splits still redistribute references and create additional structure. Retain
the left descriptor where possible, allocate the right, stage the lower/upper
halves, clear unused positions, and update links/fences atomically. This is
structural copying, not copying the canonical key bytes.

## Canonical keys and two policies

Both byte-key policies order opaque unsigned bytes lexicographically, shorter
equal prefix first. Neither interprets encoded fields. The full key is always
available to a cursor; the old inline threshold and prefix-only comparison rule
are removed.

A key allocation has canonical kind/length metadata followed by the exact
caller bytes. Validate its kind, extent and length when accessed. Empty keys
also have valid nonnull key allocations. The allocator's single-object bound,
including metadata/alignment overhead, is authoritative; there is no separate
48-bit or other B+ key-length cap.

The interning policy accepts a borrowed process-memory byte span and an explicit
key allocator. Search the pool first. On a miss, create one immutable key and
insert that same reference as the pool's stored key and value. On a hit, reuse
the existing reference without allocating key bytes.

The target policy accepts the canonical handle for insertion and adopts its
reference. It must not allocate another copy or ask the interning tree to intern
its own new entry. Both instantiations share the same routing/split/merge code.

Lookup types and insertion types are distinct. Both trees accept borrowed bytes
for find/lower_bound, including temporary query seek bounds. Read-only lookup
does not intern. A target insertion can obtain a byte probe from its canonical
handle to perform the ordinary search.

A canonical handle is scoped to its pool/allocation domain. Reference equality
can establish equality, but unequal references or pointer addresses cannot
establish byte ordering. Public adoption must reject incompatible domains.
Stored keys use provider reference codecs, not native address bytes.

FixedKeys remains a separate generic policy with a freshly constructed stateless
comparator and no caller-key default-construction requirement. Persisted policy
identities must be stable across platforms; custom policies supply distinct
node tags. Compiler type-name hashing is not a persistent identity scheme.

## Roots and routing

Root is the top descriptor reference, typed height and total entry count.
The canonical empty root has null top, height zero and count zero. Equality
compares those three parts. Copying a root preserves another view of the same
logical tree; it does not create an independently mutable fork.

StoredRoot uses stored references and big-endian numeric fields; zero-filled
storage is empty. The owner admits its root-holder writes before installation.
A root/context must belong to the same binding domain and tree owner.

A branch separator is the inclusive lower routing fence of its right child,
not necessarily that child's current smallest key. Route after separators less
than or equal to the probe under the policy's ordering. Removing a former
minimum does not require refreshing ancestors. Slots remain logically sorted.

Independent trees share interned immutable key objects, but never descriptors
or mutable field-ID ranges. Published versions of one tree intentionally share
the descriptor layout and resolve its fields through different slot snapshots.

## Mutation preparation and joint insertion

An operation has three phases:
1. Read-only planning computes the target path, field shifts, split/merge
   cascade, link edits and checked resulting roots/counts.
2. Preparation creates required immutable allocations, reserves field IDs,
   captures all key/value meanings and prepares every slot/root-holder write.
   Caller-owned bytes/values are captured before the preparation call returns.
3. Installation performs no allocation, comparison, validation or user callback.
   It installs the complete slot change and prepared owner roots.

Intern-and-insert uses one common session for both trees. Prepare the intern
result, target insert and all publication records before installing either.
Staged reads must see earlier prepared pool changes so repeated keys within a
joint operation reuse the same canonical allocation.

A failure leaves both working trees, their roots and earlier successful writer
work unchanged. A failed session is discarded; partially prepared sessions are
not reusable. Unreachable private allocations may remain for provider rollback
or reclamation. No new store savepoint API is assumed.

Ordinary operation results return the new runtime roots. Publishing is still
the owner's transaction operation. Abandoning the transaction discards its
working roots and ID state; published readers never acquire abandoned objects.

Removing a target entry does not remove its canonical key from the pool.
First-build pool retention lasts with the domain. Eviction/reference counting,
cross-domain pools and reclamation of historical payloads are separate work.

## Insert and split

Search using probe-to-stored comparisons. Replacement changes the value binding,
retains the key reference and leaves the root's top/height/count unchanged.
For a new entry with leaf room, shift higher bindings and increment occupancy.

For a full leaf, combine the existing entries and new one in a preparation
image. Keep the lower ceil((capacity + 1)/2) entries in the left leaf and move
the upper entries to a new right leaf. Link left -> right -> old successor.
Promote the first right key's existing reference as a routing fence.

For a full branch, split the child sequence deterministically, promote the
middle separator and redistribute the remaining fences. Propagate upward.
A top split creates a new branch descriptor and increments root height.
No split, separator reuse or node merge creates duplicate interned key bytes.

## Erase, merge and shrinking

Absent erase returns absent and the identical root without reservation or writes.
A present erase shifts remaining bindings and clears the suffix. For sparse
nodes use deterministic merge-only relaxed occupancy: prefer a fitting left
sibling, otherwise a fitting right sibling; do not redistribute/borrow merely
to restore a strict half-full invariant.

Merge when the combined contents fit, retaining the left descriptor, updating
its forward link and removing the right child plus adjacent parent fence.
Repeat applicable merges on the affected path. Internal merges insert the
parent fence between the two child sequences.

No empty non-root leaf remains reachable. If an empty leaf has no sibling
under its unary parent, find its predecessor using the search path: ascend
to a left sibling subtree, then descend rightmost. Repair the forward link
and remove the empty path upward. No whole-tree predecessor scan is needed.

Non-root branches may have one child; zero-child branches are removed.
Collapse a root with one child in the same operation, repeatedly if necessary.
An empty tree returns the canonical null root. Clear current bindings for
retired positions/descriptors as part of the mutation; older slot snapshots
retain the prior links. Physical reclamation is the provider's responsibility.

## Cursors and query boundary

A forward cursor holds a leaf descriptor and typed position, not a root-search
path. Next follows the forward slot link when the current leaf ends. It uses
the same supplied context throughout a scan.

Published cursors/key views live with their pinned context, even after cursor
advance/destruction. Writer cursors/key views are invalid after the next change
to that logical tree. Checking uses a per-tree owner token/mutation epoch,
including empty-tree cursors; a single global latest/root counter is insufficient.
That bookkeeping is runtime/provider state, not a process pointer in a node.

Reject temporary contexts at compile time. Diagnose end access, closed/foreign
contexts and checked invalidation. Callback exceptions propagate; installation
never invokes callbacks. Tree owners/callbacks must not invalidate their context
or interleave another write while a mutation session is prepared.

Query's index adapter supplies its borrowed seek bytes to lower_bound and obtains
a complete borrowed key from the cursor. Key-encoding's structural comparison
can identify matched/differing fields; query chooses the next zigzag seek.
The B+ engine does not acquire a key-encoding/query dependency.

## Cost and build contract

Find uses O(height * log(capacity)) policy comparisons plus slot-resolution and
key-byte costs. A radix binding adds its own bounded height per resolution;
do not hide that factor. A scan descends once then follows leaves.

Middle insertion may write O(capacity) field bindings. Structural cascades
prepare O(height) nodes, with their bounded slot arrays. The radix binding
copies each affected shared radix node once per transaction/session according
to its own ownership rules. Descriptor-copy count is not radix-copy count.

Generic code is header-only and platform independent. Use include/gyldan/
bplus_tree/, cmake/, tests/ and dev-docs/ with CMake presets, an INTERFACE target
and installed/add-subdirectory consumers. Keep integration-only radix
dependencies outside the generic engine. No preprocessor conditionals or
native OS calls belong here.

## Implementation and acceptance sequence

1. Validate the binding protocol, shared mutation session and typed
   construction/destruction with the shared_ptr allocator; implement a radix
   binding over AllocationStore without a second copied descriptor directory.
2. Implement fixed descriptor/root types and fixed-key reads/cursors.
3. Implement insert/split with staged slot updates and exact immutability checks.
4. Implement erase/merge/unary-path removal/root collapse and invariant walkers.
5. Implement direct/adopt byte-key policies, pool and joint preparation.
6. Export GoogleTest world-based model suites, then run plain/checking,
   shared_ptr and radix integrations through GCI in parallel across platforms.
7. Verify installed and add-subdirectory consumers, every public header,
   source rules and ASan/UBSan.

The production headers implement this sequence. The initial MacBook probe remains
reference material; none of its scratch directories were copied. Validation
records execution separately and makes no performance-optimum claim. The first
binding captures metadata/value fields in immutable semantic records rather than
packing small metadata inline; changing that representation is a binding optimization.
