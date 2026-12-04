# Logical record encoding

`schema/records.taut.py` is the single schema for logical records and commit
bodies. `taut-proto==0.12.0` generates the C++ output under
`include/gyldan/core/generated/cpp`. The generated API/types and runtime are
installed with Core. Taut requires one compiled `foundation.cpp` owner;
`gyldan::core` propagates the exported `gyldan::taut_foundation` static target.
Core's own adapters remain header-only. A program must not supply a second
Taut foundation owner; shared runtime composition is a separate integration
requirement for applications using other generated Taut schemas.

The installed package includes the schema and the records-4 fixture
vectors in `fixtures/records.v4.tsv`. The typed constant
`record_encoding_version` has value 4. The journal stores this version in its kind header.
Journal framing, checksums, transaction UUID framing and frame size and
durability rules stay outside Core.

## Logical representation

`Records` has owning factories for root, child, close, begin, create, set,
remove, set_store and merge. `Commits::make` captures an optional numbered
change, its predecessor/lifecycle position, ordered per-operation decisions
(including dropped writes), and the complete ordered creation UUID list. The
provider supplies the final decisions; decoding never recomputes them.

Set fields 5, 6 and 7 hold the keyed incarnation, authored placement and
optional repeat recipe. A live keyed Set requires an incarnation. A rank is
positive and fits unsigned 64 bits. Each token includes its owning handle UUID.
Delete and unkeyed operations carry no placement metadata. Commit field 5
holds activation sequences ordered by scope, record, definition and storage
name. An activation includes its owner's coordinate, the scope's before
version and the resolved binding proof. Entries are ordered by final token.
Entry field 4 is absent for ordinary initialization and otherwise contains a
32-byte repeat recipe. Explicit null, a duplicate field, a different type or a
different length is invalid. The pinned generator applies the Core presence
rule for this specific field after generation.

`RecordedUnit` checks the complete unit before replay: one lifecycle record
with unnumbered commit, or begin/merge followed by ordinary effects with a
numbered commit, a decision for every effect, a matching starting local change,
and complete nonduplicated creation identities. Replay ordering remains the
explicit order in commit metadata. Counter continuity is checked without
wrapping. Unit UUIDs are supplied separately, once per transaction.

The schema's choice arms identify kinds; no additional model type tag is
invented outside that choice. Text and property names use byte-string payloads
to preserve arbitrary native bytes. Reals use exactly eight bytes containing
big-endian binary64 bits to retain signed zero and every NaN payload. Real keys
reject NaN and use canonical positive zero. Integer keys use one magnitude form
regardless of whether the runtime value fits int64. Model integer values remain
separate int64 and bigint arms. A null reference is the reference arm with no
UUID target; explicit null has its own arm.

Version 3 assigns value kind 7 to byte strings and stores the bytes in
`ModelValue` field 8 as a CBOR byte string. The field is required for this kind,
including an empty byte string, and absent for all earlier value kinds. Earlier
values keep their seven-field representation. The pinned generator enforces
omission and rejects explicit null for field 8. The catalog upgrader reads records 1 through 3 and writes records 4.

Bigint payloads contain a sign and canonical most-significant-first magnitude:
zero is empty/nonnegative, leading padding and negative zero are refused.
UUID payloads are exactly 16 bytes in UUID byte order. Change/operation counters
use Taut's arbitrary integer scalar (CBOR tags 2/3) so the entire unsigned 64-bit
domain is representable despite Taut's ordinary INT being signed int64. Core
refuses negative or oversized counters. These are schema-defined CBOR fields,
not a parallel fixed-width record format.

Records 4 represents a Version as a captured directed acyclic graph.
Each node records a handle UUID, its local change and ordered links to
earlier nodes. Each link records its mode. The receiver is the final node
of the canonical depth-first postorder. Two captures of one handle can
appear at different cutoffs or with different captured ancestry.

Decoding checks link direction and modes, unique direct parent IDs,
canonical order, reachable nodes, and local record identity. A child
record carries its distinct direct links in order, including each link's
mode and creation capture. The first link identifies the owner. The
provider checks existence, recorded topology, historical cutoffs and
causal compatibility against database state. Records 3 used an ordered
single-parent chain and requires journal conversion before normal open
under records 4.

## Ownership and hostile input

Generated Taut byte-string fields borrow input. Core's `Record` and `CommitBody`
are immutable owning `RecordDocument` wrappers: they pin copied backing bytes
and expose a const generated `wire()` view. Copies share that backing safely;
moves preserve it in the destination. References from wire() must not outlive
the document. `from_wire` freezes an explicitly borrowed generated builder into
an owned document. Prefer the Core factories for ordinary application calls. Borrowed access to
wire/encoded data is rejected on temporary documents at compile time.
`RecordFields` supplies checked generated-to-Core value/key/version/UUID/change
conversions for replay adapters.

`encode` returns owned bytes; `decode_record` and `decode_commit` return owned
documents. Their default `DecodeLimits` are budgets for untrusted input, not
model/provider limits. Trusted `from_wire(wire)` and the `Records`/`Commits`
factories derive total-byte, string-byte and element budgets from the actual
materialized encoding, retaining structural/semantic/canonical checks and the
schema's depth bound. They impose no additional numerical value or transaction
size cap. `from_wire(wire, explicit_limits)` still enforces a caller's supplied
budget. Replay of larger valid records must supply its justified admission
budget explicitly; untrusted defaults are never widened globally.

`DecodeLimits` independently bounds total input, byte-string length,
total CBOR elements and nesting depth. An allocation-free structural pass
checks lengths and limits before copying input or invoking Taut's tree decoder.
Depth is capped at the external runtime's supported 32; maps are bounded by the
schema's largest map (10 fields). No input-sized reserve happens from an
unchecked wire length. Allocation failure remains a resource error.

Generated field decoding is followed by Core semantic validation and a
byte-for-byte re-encoding check. Nonminimal encodings, reordered/unknown map
entries, invalid choices, missing fields, padded magnitudes, wrong UUID/float
widths, trailing bytes and impossible counter/ancestry forms are refused with
`base::Damaged` and the applicable CORE-69 reason. Native factory misuse can
also raise Damaged for an invalid logical record; property-name factories
retain Core's ValueError for an empty name.

## Reproduction and independent vectors

```console
python tools/regenerate_records.py --check
uv run --no-project --with taut-proto==0.12.0 python tools/generate_wire_fixture.py --check
```

The regeneration script invokes pinned `uvx`, normalizes runtime resources to LF,
applies the [documented Taut patches](../third-party/TAUT_PORTABILITY.md),
compares every source byte and checks `schema/generated.sha256.json`. The patches
cover recursive CBOR type completion, GCC UBSan constant callback storage and
preservation of BigInt values in extension rewrites.
Generator manifests containing
local output paths are ignored and excluded from installation. The manifest
consistency check runs with standard-library Python in CTest; rebuilding with
Taut is not required by consumers or remote test machines.

The version 2 corpus is generated independently through Taut's Python schema
codec. It covers every value and key kind available in that version, all record
kinds, null references, text containing arbitrary bytes, NaN payloads and
unsigned 64-bit counter limits. The C++ tests verify those earlier bytes and
check the new byte-string encoding against a fixed CBOR vector. Other tests
exercise Core factories, ownership after input
mutation, every truncation point, invalid choices, size/depth/element limits,
unit replay decisions and seeded byte mutations. Taut's MIT license is retained
in `third-party/TAUT_LICENSE`.
