# Python contract implementation

The first implementation supplies installable Python 3.12+ values, errors,
ABCs, immutable conditions and query descriptors, plus reusable pytest cases.
It has no runtime dependency outside the standard library. The C++ Core and
Query repositories are semantic references, not Python imports.

Existing class names, value field order, built-in UUIDs and operation spellings
are preserved. `PropertyKey` validates canonical UUID text, text and tagged
keys. `PropertyValue` validates concrete scalar payloads immediately. Its
equality/hash preserve float bits and numeric alternatives; providers implement
separate exact numeric query comparisons. Python integers are never narrowed
before checking the explicitly selected type.

## Query contract selected for this implementation

The shared implementation is `gyldan_core.query`. Construct a leaf with
`Condition.leaf(name, Look.entry(key), Test.equals(value))`, or use the
original `Condition.leaf(Look(name, kind, key), Test(...))` form.
Look kinds are `SINGLE`, `ENTRY` and `ANY_ENTRY`; entry selectors require an
actual key. Tests are `EXISTS`, `EQUAL`, `IN`, `RANGE` and `SUBSTRING`.
Use `Test.substring(value)` with a single text or bytes value to match that
same kind at a scalar or selected entry. Ranges carry optional
`Bound(value, inclusive)` lower/upper bounds. Bytes compare lexicographically
by unsigned byte value. Empty `all_of()` is true and empty `any_of()` is false.
`&`, `|` and `~` construct immutable trees without a database read.
Malformed shapes and cross-family range bounds are refused at construction.
Evaluation belongs to the provider.

`Handle.instances_of(id)` and `find(id, condition)` return `QueryCursor`.
Iteration supplies `ConceptInstance` objects bound to the original handle.
`cursor.metadata(instance)` supplies `QueryMetadata`: instance/actual-concept
identities, a `QueryView` (committed `Version`, optional transaction UUID and
revision), separate class-schema `Version`, finite descriptor graph and an
explicit `class_available` flag. `ConceptDescriptor` owns its name, optional
Python name, parent identities, resolved property descriptors and schema stamp.
Property metadata includes shape/type/target fields as immutable typed pairs.
Recursive target schemas link by identity. Descriptor graphs are read-only.

PYC-43 now supplies the object-facing reading, snapshot, membership and
state APIs. See [the concrete addendum](OBJECT_LAYER_API.md); it closes the
scalar-reference and live-cache read gaps. The
[catalogue/history addendum](CATALOG_AND_HISTORY_API.md) now adds the common
folder contract, explicit layer history, ordered parents and convenience calls.

## Conformance scope

Both packages passed installed-wheel tests through GCI; see the
[platform results](../../gyldan-test-py/dev-docs/VALIDATION.md). Core Py's
standalone GCI adapter also passed on WSL in both configurations.

Providers expose a pytest `storage_factory` callable fixture and subclass
`gyldan_core.conformance.cases.ModelCases` in a collected test class.
The shared suite tests bootstrap, definitions/defaults, builders, tagged keys,
transactions, history, versions, children, merges and query metadata. Seeded
seven-layer traces compare each read with an independent slot model for both
COW-over-overlay and overlay-over-COW trees. Native filesystem, durability and
rebuild evidence requires native providers and is not established by Test Py.

The shared suite now also supplies `LayerCases` and `QueryCases` with the same
`storage_factory` fixture. Folder providers supply `catalog_factory` and subclass
`CatalogCases`. Test Py runs all four groups. Two 700-operation Query traces
check independently generated predicates against live/staged/fixed state over
seven-layer trees, with simultaneous transactions, removals and full/selected
merges. History checks never impose an order on unrelated layer counters.

`DatabaseCatalog`, `DatabaseInfo`, `DatabaseProblem` and `select_database` own
the common folder-facing contract and full-inventory selection rules. Test Py's
`MemoryCatalog` exercises those rules without touching files. Native scanners,
header validation, durability, rebuild and interprocess locking remain work for
native providers; none is implemented in this standard-library-only package.

History defaults to the receiving layer; `layer_uuid` explicitly selects a
reachable ancestor. Multiple-parent handles use ordered precedence and an
explicit merge destination. Shared ancestors with incompatible frozen versions
are refused because Version contains a unique coordinate per layer. Exact
concept lookup remains the default, with derived lookup explicitly requested.
See the addendum for signatures, lifecycle policy and examples.
