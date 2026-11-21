# gyldan-base design

Status: 16 November 2026. Design for the first implementation. This document
implements the semantics of [REQUIREMENTS.md](REQUIREMENTS.md); API names beyond
that document's requirements remain proposed. No source has been implemented
or runtime test result claimed by this design pass.

## Responsibility and implementation boundary

This repository supplies the shared C++ vocabulary: semantic-number machinery,
byte quantities, UUID values and source concepts, byte views and codecs,
CRC-32C, SHA-256, fixed-order integer fields, storage admissibility concepts and
the shared `Damaged` exception. Beyond the C++ standard library, its only
production dependencies are the ones BASE-1 allows for CRC-32C: the compiler's
CRC-32C intrinsics and the query whether the processor has them (`cpuid`;
`getauxval` on Linux AArch64). It knows neither database model nor storage
organization.

An implementation agent may add headers, isolated tests and their build
description in this member. It may not implement OS entropy, file operations,
database IDs, transaction numbers or record formats here. OS entropy belongs to
[gyldan-files](../../gyldan-files/dev-docs/REQUIREMENTS.md); semantic numbers
belong to their meaning's owner. The current task authorizes documentation
only. External libraries and the other members are reference-only inputs.

Test dependencies are GoogleTest and the generic support of
[gyldan-testing](../../gyldan-testing/dev-docs/REQUIREMENTS.md). That support's
production dependency on base does not make base depend on it in production.
Bootstrap compilation of base headers must work with nothing beyond what BASE-1
allows, before the shared testing harness exists.

Follow the [shared brief](../../dev-docs/DESIGN_BRIEF.md),
[contract ownership](../../dev-docs/DEPENDENCY_CONTRACTS.md) and the stated
[C++ coding standards](../../dev-docs/CPP_CODING_STANDARDS.md). In particular,
there are no preprocessor conditionals, control-flow bodies are braced, and
semantic interfaces use named quantities. Proposed standards do not silently
become additional requirements; choices adopted below are identified as such.

## Header structure

The following layout is proposed. Each public header includes only its own
prerequisites and is independently includable in more than one translation
unit without a compiled base library.

| Header family | Owns | Does not own |
| --- | --- | --- |
| `number.h`, `byte_quantity.h` | `TypedNumber`, `NumberAccess`, byte count/offset/alignment | Domain-specific counters or arithmetic meaningful only to a caller |
| `uuid.h`, `uuid_source.h` | Canonical UUID bytes/text/order/hash, source concept, deterministic test source | OS entropy, global uniqueness registry |
| `bytes.h`, `byte_codec.h` | Owning bytes, borrowed views, bounded field reading/writing | File, frame or model formats |
| `fixed.h` | Exact-width big-endian fields and safe conversions | Atomic publication or pointer packing |
| `crc32c.h`, `sha256.h` | Incremental checksums; CRC-32C uses processor instructions where present | Checksums computed by the operating system or another library, cryptographic authentication policy |
| `plain_value.h`, `store_object.h` | One definition of admissible value/object rules and stored-field declarations | Allocation, relocation or transaction state |
| `error.h` | `Damaged`, common damage reasons, base-local errors | Common superclass for all Gyldan errors |

Implementations are inline or templates. Private helpers stay in their owning
header or a corresponding private header. There is no omnibus header required
by consumers and no `.cpp` library to link.

## Semantic numbers and arithmetic

`TypedNumber<Derived, Representation>` stores one unsigned representation and
supplies equality and ordering only between the exact derived type. It has no
conversion operator, public raw getter or inherited increment/addition. The
derived type owns its legal factories and operations. The representation is
a template parameter; byte quantities have narrow test forms and production
aliases using a documented 64-bit unsigned representation.

`NumberAccess` is the sole named representation bridge. Its operations belong
at codecs, OS adapters and typed-number indexing boundaries. They
must not allow `make<Alignment>` to bypass validation. Each number author
defines its permitted checked construction and packing access; an unsupported
conversion is ill-formed. The source check flags use of this bridge outside
designated representation-boundary files. This is an access convention plus
mechanical audit, not a claim that a public C++ symbol is inaccessible.

`UnsignedTypedNumber` recognizes a typed number backed by an unsigned integer;
plain integers, signed representations and unrelated wrappers do not qualify.
An indexed structure requires this concept and uses `NumberAccess` both to
read the index and to construct an index of the same semantic type. Its other
interfaces continue to use the semantic type. The concept and access protocol
must work for a consumer-owned number with a narrow test representation.

Normal APIs take `ByteCount`, `ByteOffset` and `Alignment`. Counts and offsets
are constructed from integers only through named calls, proposed as
`ByteCount::bytes` and `ByteOffset::at`; neither an implicit conversion nor a
public raw getter is available. Author-controlled factories are the permitted
conversion boundary and do not require every caller to use `NumberAccess`.

BASE-17 and BASE-18 fix the following behavior. Arithmetic either returns its
exact result or raises the one base-local `InvalidArgument` with its named
reason. Divisibility by zero returns false and never divides or throws.

| Type | Permitted operations | Invalid case |
| --- | --- | --- |
| Byte count | Zero, object size, named byte/kibibyte/mebibyte construction, sum, divisibility | Overflow; zero divisibility returns false |
| Byte offset | Zero, offset plus count, distance to a later offset, alignment query, align upward | Overflow; negative distance |
| Alignment | Object alignment, word alignment, validated power-of-two size, stricter of two | Zero or a non-power-of-two value |

Check subtraction or division bounds before addition/multiplication; alignment
rounding must not wrap near the representation maximum. The proposed reason
spellings are `result_does_not_fit`, `alignment_not_power_of_two` and
`distance_runs_downwards`, as defined by BASE-64. A failed operation changes no
operand. Narrow representations make
every boundary case reachable in a small test.

## UUID values and sources

`Uuid` contains exactly 16 canonical bytes. Nil is all zero. Equality compares
those bytes; order is their unsigned lexicographic order. Text formatting uses
36 characters, lowercase hexadecimal and separators after groups of 8, 4, 4,
4 and 12 digits. The parser accepts uppercase, lowercase and mixed-case
hexadecimal digits, but no braces, whitespace, URN prefix, omitted separator
or trailing characters. Formatting always returns lowercase text.
Parsing and formatting preserve all 128 bits, including nil and reserved UUID
versions; generating version 4 UUIDs is a separate source obligation.

The parser validates length and every character before returning a value. It
raises `InvalidArgument` with `not_uuid_text`; optional position and diagnostic
details do not create additional error categories. It never
returns a partial UUID. The hash uses all bytes and equal UUIDs have equal
hashes; its algorithm is not a persistent format, and hash iteration order
must never control deterministic storage layout. The representation has size
16, alignment one and no padding, is trivially copyable and standard layout,
and is admissible as both a header field and a plain stored value. Byte and
text factories are `constexpr`; valid compile-time values, including versions
other than 4, equal runtime values with the same bytes. A malformed text value
cannot produce a successful constant expression.

`UuidSource` requires a stateful `next()` returning this same `Uuid` type.
Callers receive a source through their traits or constructor. Base creates no
global generator and never calls `random_device`, OS APIs or an entropy file.
Production `SystemUuidSource` is supplied by files, with fresh OS entropy for
each generated version 4 UUID and fork-safe behavior (BASE-24 / FILES-51).
The variant/version bit layout follows [RFC 9562 section 5.4](https://www.rfc-editor.org/rfc/rfc9562#section-5.4).

`CountingUuidSource` is explicitly a deterministic test double, not a random
source. Its proposed sequence advances a counter through the 122 payload bits
in byte-significance order, setting the version nibble to 4 and the variant
bits to `10` for every result. Starting with zero payload produces a nonnil
UUID; ascending payloads give ascending canonical bytes. Separately constructed
default sources repeat the same sequence. Exhaustion refuses with
`InvalidArgument(result_does_not_fit)` rather than wrapping or repeating.
It is intentionally not a security or concurrent identity service. A test
needing independent namespaces supplies independently configured sources.

UUID values can be copied freely and shared read-only. Sources are owned by
their caller and need external synchronization if shared by writing threads.
No database or process lifetime is retained by a UUID value.

## Bytes, bounded codecs and fixed-order fields

`Bytes` owns a contiguous growable sequence of octets; `ByteView` is a borrowed
read-only span. The view retains no owner. It expires when its owner is
destroyed, resized in a way that invalidates addresses, or otherwise invalidates
the viewed bytes. Codecs never retain a supplied view beyond the call.

Field helpers take a view or owning byte sequence, a `ByteOffset` and a
declared width/type. They read and write unsigned and signed 8-, 16-, 32- and
64-bit quantities and UUIDs. The whole range is validated before accessing or
modifying it, using `at <= length` and `width <= length - at` to avoid overflow.
An out-of-range read raises `InvalidArgument(read_past_end)` as BASE-64
requires; a higher-level decoder may translate it to `Damaged(cut_short)` at
its own persisted-format boundary. Proposed writes extend `Bytes` when needed,
after checked endpoint calculation and capacity preparation, and then copy
the complete encoded field. Endpoint overflow gives
`InvalidArgument(result_does_not_fit)`; allocation failure leaves the prior
bytes unchanged. `view_of(text)` borrows the text's existing octets without
encoding or copying. Appending a byte view preserves its order and supports
a view into the destination by recording its offset before any reallocation.

All numeric wire fields use big-endian byte order. Byte operations assemble
or split the unsigned representation explicitly, so unaligned views are safe
and host endianness does not change the bytes. Signed fields use a specified
two's-complement bit encoding and range-aware conversion; avoid signed shifts
or overflow while constructing the bits. UUID codecs copy canonical bytes,
without platform GUID field rearrangement.

### Fixed-width type resolution

BASE-42 requires rejecting platform-sized integer spelling, but its proposed
`Fixed<std::uint64_t>` cannot portably distinguish that alias from its
underlying built-in type. An alias does not create a new C++ type; this is a
language constraint, not a missing trait. See the
[C++ typedef rule](https://www.eel.is/c%2B%2Bdraft/dcl.typedef).

The proposed resolution is nominal width tags (`WireU8`, `WireU16`, `WireU32`,
`WireU64` and signed equivalents), with `Fixed<WireU64>` and the public alias
`FixedU64`. `Fixed<long>` and all raw-integral template arguments are rejected,
even where a fixed-width typedef aliases that integer. Consumer code normally
uses the named `FixedU16`, `FixedU32` and `FixedU64` aliases. This changes only
an explicitly proposed signature while preserving the requirement's portable
width intent. The coordinator must keep consumer designs consistent with it.

Each fixed field contains one exact-width unsigned storage word holding the
big-endian bit representation. Its size and alignment equal those of the
corresponding fixed-width integer, with no padding. It is trivially copyable
and standard layout. Default construction stores zero; interpreting valid
mapped bytes must not run that constructor or overwrite those bytes. All bit
patterns are valid. Store/generations owns establishing the C++ object
lifetime before typed access; byte codecs remain available for unaligned raw
views. UUID fields retain their separate size-16, alignment-one contract.

A conversion is available only if the destination type's entire range
contains the source type's range. Reject `bool`, signed-to-unsigned,
unsigned-to-signed unless the signed destination is strictly wider, and every
narrowing conversion. This applies equally to integer and other fixed-order
inputs, including assignment and nonshift compound assignment. A literal is
judged by its type. Reads convert to the represented integer type; a particular
small value never makes a forbidden source type acceptable.

### Fixed-field access and arithmetic

BASE-44 requires exactly one untorn load or store of the stored word per
access, without ordering other accesses. Byte swapping and arithmetic occur
on a local copy. `encoded()` takes one word load, then constructs its
most-significant-byte-first array locally; `set_encoded()` prepares one word
locally, then performs one store. Neither loops over the stored bytes.

The proposed runtime primitive is a relaxed standard-library atomic reference
to the existing word. It must satisfy both always-lock-free operation and
required alignment no stronger than the integer's alignment, so the required
layout does not change. A constexpr branch uses ordinary value operations.
No atomic wrapper, lock or ownership state is embedded in the field. Whole
object copying remains ordinary copying; it is not a concurrent atomic access.
Neither these operations nor a compound update supplies publication ordering.

Lock freedom alone does not promise one instruction: the standard exposes
[lock freedom and required alignment](https://www.eel.is/c%2B%2Bdraft/atomics.ref.generic),
not instruction count. The implementation must verify generated loads/stores
for each supported target/compiler and expose only verified width capabilities
through compile-time predicates. A width exceeding the machine word, requiring
a lock or lacking the one-instruction access is rejected when instantiated.
Do not claim BASE-44 complete from `is_always_lock_free` alone. If this route
cannot satisfy a required target, record the concrete mismatch before changing
dependencies or weakening the requirement. No such target validation is
claimed by this document.

Reject non-eight-bit bytes and hosts with neither big-endian nor little-endian
native order at compile time. Select host conversion with braced
`if constexpr`; selected capability headers may contain target facts without
preprocessor conditionals. These remain header-only implementation details.

Provide all compound operators required by BASE-45 and both prefix/postfix
increment and decrement. Each captures one load, computes locally and stores
once. Addition, subtraction, multiplication and increment/decrement calculate
in unsigned bits modulo 2^N, then interpret the result as the represented
signed or unsigned type; signed overflow is never evaluated in C++ arithmetic.
Other arithmetic follows the represented integer operation on its defined
domain. Division by zero, signed minimum divided by minus one, and invalid
shift counts remain operator preconditions rather than invented damage
categories. Shift operands may be any integer type; the BASE-43 lossless gate
applies to all other compound operands. A compound update is not an indivisible
read-modify-write and must not be used as one.

## Checksums

CRC-32C and SHA-256 are header-only. SHA-256 is portable software; CRC-32C
has a portable software update and uses processor instructions where present
(below). They have fixed-size state, allocate nothing, consume exactly the
supplied octets and are independent of chunk boundaries. Neither includes
framing, padding belonging to a file format, or an omitted checksum field on
the caller's behalf.

CRC-32C uses the Castagnoli polynomial, reflected update convention, initial
all-one state and final complement. Compile-time lookup tables are a local
performance choice. The software update uses eight compile-time slicing tables
to process eight octets together, with bytewise tails. Explicit octet assembly keeps this
independent of host byte order and alignment; it remains allocation-free and
usable during constant evaluation. All supplied octets still contribute to
the same checksum, including across arbitrary incremental chunk boundaries.
`value()` does not reset or mutate the running state. `Checksum32` is
a semantic type; writing it as a field uses the normal big-endian codec.
Protocol-specific checksum byte ordering from a reference must not override
Gyldan's field order. Test against the vectors in
[RFC 3720 appendix B.4](https://www.rfc-editor.org/rfc/rfc3720#appendix-B.4).

At run time, CRC-32C uses the processor's CRC-32C instructions when the build
can reach them and the processor has them: SSE4.2's `crc32` on x86-64 and the
CRC32 extension on AArch64. Both update the same reflected register as the
software tables, so the checksum is identical on every path. Because each
instruction waits for the previous result on its register, long input is
split into three equal lanes updated together (8 KiB lanes, then 256-byte
lanes, then the remainder in order), and the lanes are joined by advancing a
register over a lane of zero bytes: multiplication by x^(8n) modulo the
polynomial, tabulated at compile time. The instructions for one compiler and
target are in `platforms/<name>/gyldan/base/detail/crc32c_hardware.h`; the
build selects exactly one directory by the include path, and `software`
otherwise, so no source has a preprocessor conditional. The processor is
asked once per process (`cpuid` on x86-64; the kernel's hardware capabilities
through `getauxval` on Linux AArch64; always present on arm64 macOS).
Constant evaluation always uses the software update.

SHA-256 follows [FIPS 180-4](https://csrc.nist.gov/pubs/fips/180-4/upd1/final):
fixed block processing, a partial-block buffer and tracked message length,
producing 32 digest bytes in standard digest order. The proposed `finish()`
finalizes a copy, making repeated finish calls identical and allowing the
original state to accept later input. The local choice for message-length
overflow is to refuse before changing state with
`InvalidArgument(result_does_not_fit)`; this revises only the proposed
unconditional `noexcept` on `add()`. No OS or external crypto library
is a prerequisite. Acceleration is optional future work, not first-build scope.

Checksum state is caller-owned and not concurrently mutable. One-call methods
are wrappers around the same incremental implementation; they must not become
independent algorithms that can drift.

## Admissible stored objects

`PlainValue` is the required combination of trivially copyable, standard layout
and alignment no stricter than an eight-byte word (proposed as
`alignof(std::uint64_t)`). It is not sufficient proof of persistence safety: a raw
pointer can satisfy both traits. `StoreObject` additionally requires standard
layout, trivial destruction and the absence of process addresses, including
addresses hidden in nested records or containers.

The proposed concept in the requirements checks only the first two facts and
cannot establish the third. The design therefore adds a proposed explicit
stored-field schema for user-defined records. Its field descriptors recursively
accept approved address-free leaf types and approved stored-reference wrappers;
they reject raw pointers, C++ references, owning STL containers and unregistered
nested records. A noncopyable stored-reference field is permitted: trivial
destruction does not require a copy constructor. `StoreObject` combines the
ordinary traits with this schema's admissibility result.

A companion syntax-aware check verifies that the schema lists every nonstatic
field and inspects all registered records, including inactive platform source
files. The type concept alone must not be advertised as reflecting arbitrary
members. The schema and structural policy live here, with common checker
plumbing coordinated through testing. A missed field is a build/source-check
failure, not a default opt-in. A simple pointer-free struct, a noncopyable
stored-reference record, an omitted-field schema and nested pointers are all
required fixtures.

This machinery detects structural address-bearing types; it cannot prove that
an arbitrary integer was never manufactured from an address. Prohibiting that
encoding is an author obligation checked at the named representation boundary.
Schema registration is evidence of an audited storage contract, not permission
to cast addresses to integers. A structure whose `PlainValue` template argument
is address-bearing must fail when its stored node is checked as a `StoreObject`.

Stores own zero-filling, alignment, initialization, object lifetime and the
rules for making a copy. They must not infer from `StoreObject` that a type is
trivially copyable or that `memcpy` automatically starts its lifetime. Those
are separate checks where the store chooses its cloning mechanism.

## Errors and success-path cost

`Damaged` is the only cross-repository error type supplied here; it derives
from `std::runtime_error`, not a new common Gyldan superclass. Its `reason()`
returns a named `Damage` value. BASE-63 and BASE-65 prescribe generic byte-level
meanings; the proposed enum spellings and their complete mapping are:

| Reason | Meaning |
| --- | --- |
| `cut_short` | Bytes end before the encoded item is complete. |
| `unknown_kind` | The item is the wrong kind for its place, or its kind/version is unknown. |
| `invalid_value` | A value is outside the domain its place permits. |
| `not_canonical` | An otherwise representable value is not in its unique accepted form. |
| `checksum_mismatch` | Content and its recorded checksum disagree. |
| `trailing_bytes` | Bytes remain after the encoded item ends. |
| `inconsistent` | Two parts required to agree do not. |
| `missing` | A required value is absent, including a null or empty place. |

Domain owners may add structured diagnostic context, but shared enum values
never name a model object, tree, segment, header or other stored domain item.
Each consumer specifies which generic reason its damage case raises; a
consumer needing a more specific failure category defines its own error.

Other repositories own their operational errors, including locks, I/O,
transaction outcomes and model validation. Ordinary absence is a result where
the caller's contract says so, not generic damage. Base's own refusals use one
`InvalidArgument`, derived from `std::invalid_argument`. Its proposed
`ArgumentFault` values are `alignment_not_power_of_two`,
`distance_runs_downwards`, `result_does_not_fit`, `not_uuid_text` and
`read_past_end`. Checks ask for the enum reason, never match diagnostic text.

Successful checks perform comparisons only. In particular, no preformatted
message, string conversion, diagnostic stream or exception object is created
before the failing branch is selected. On failure, the exception owns its
message and any copied context, so it never borrows a short-lived `ByteView`.
No exact timing promise is made; successful numeric/UUID comparison, codec
reads and incremental checksum updates allocate no heap memory. Formatting
UUID text and growing an owning byte sequence may allocate as their API says.

Typed-number operations and fixed-width accesses take constant work. UUID
comparison, parsing and hashing inspect at most its fixed 16 bytes or 36 text
characters. Checksums take linear work in the supplied byte count with fixed
state; byte copying/appending takes linear work in the bytes copied, plus any
required vector growth. No algorithm depends on database size, process state
or hash-container iteration order.

The [shared design rationale](../../dev-docs/DESIGN_RATIONALE.md) explains the
cross-component identity, diagnostic-cost and dependency policies. This
document defines their complete base contracts and acceptance checks.

## Requirement coverage and acceptance

Base owns the unit tests in this table. Consumers additionally test the
semantic types in their own layouts and error boundaries; they import rather
than reimplement the base rules.

| Requirements | Design coverage | Acceptance check |
| --- | --- | --- |
| BASE-1, BASE-2, BASE-3, BASE-4 | Responsibility, header structure | Compile every public header alone and in multiple translation units; audit includes/symbols for forbidden dependencies and duplicate primitives. |
| BASE-10, BASE-11, BASE-12 | Semantic numbers | Negative compile checks for mixed comparison/conversion, raw getter and nonsensical inherited arithmetic; audit NumberAccess callers. |
| BASE-13, BASE-14, BASE-15 | Byte quantities, named construction and narrow variants | Count/offset/alignment remain distinct; named integer factories work; implicit construction fails; narrow representations reach limits. |
| BASE-16 | Unsigned typed-number concept and indexing bridge | Accept a consumer-owned unsigned typed number; reject built-ins, signed and unrelated types; typed index round-trip through NumberAccess. |
| BASE-17, BASE-18 | Checked arithmetic | Zero-unit divisibility returns false without division; maximum sums, count-plus-offset, align-up and KiB/MiB products refuse with `result_does_not_fit` and leave operands unchanged. |
| BASE-20, BASE-21, BASE-25, BASE-26 | UUID value, text and constant construction | Round-trip arbitrary byte patterns, uppercase/mixed input and lowercase output; malformed forms give `not_uuid_text`; byte order, hash equality, nil, size 16, alignment one, no padding and constexpr/runtime equality for non-v4 values. |
| BASE-22, BASE-23, BASE-24 | Source concept and ownership split | Positive/negative source concept checks; counting results are v4, nonnil, unique, ascending and repeatable, including payload carries across fixed bits and exhaustion; files owns actual entropy/fork tests. |
| BASE-30, BASE-32, BASE-33 | Borrowed bytes and bounded codecs | All widths and UUID at aligned/unaligned offsets; short/overflowing reads give `read_past_end`; text views preserve bytes; append tests include empty and self-aliased views; output preparation failure leaves bytes unchanged. |
| BASE-31 | Checksums | Published CRC/SHA vectors; empty input; every split of small inputs; block boundary and repeated-finalization tests; no allocations during updates. |
| BASE-40, BASE-41 | Fixed byte layouts | Golden big-endian octets; exact integer size/alignment, no padding, trivial-copy and standard-layout checks; mapped existing bytes are read without zeroing; layout matches built-in-integer records. |
| BASE-42, BASE-43 | Nominal wire tags and type-level range gate | Reject raw-integral/platform-sized template inputs and all potentially narrowing conversions; accept lossless signed/unsigned combinations only. |
| BASE-44 | One-word fixed-field access | Inspect generated loads/stores at supported optimization settings on each target/compiler; reject unsupported word widths, lock-dependent access and excessive atomic-reference alignment at compile time; whole-copy and synchronization limits remain explicit. |
| BASE-45 | Fixed-field arithmetic | Every compound operator and prefix/postfix increment/decrement against a host-integer reference on its defined domain; independent modulo-bit oracle for signed/unsigned wraps; one load plus one store per compound update. |
| BASE-46 | Host capability checks | Compile-time rejection fixtures for non-eight-bit and mixed-endian host descriptions; supported little/big-endian conversion paths yield identical bytes. |
| BASE-47, BASE-48 | Encoded bytes, zero construction and value conversions | Golden encoded arrays, set/get round trips, one-load/store access, default zero, implicit value read and accepted/rejected integer/fixed construction and assignment pairs. |
| BASE-50, BASE-51 | Concepts, schemas and field audit | Trait fixtures include over-word alignment; noncopyable valid store record; hidden pointer, omitted field, nontrivial destructor and nested invalid record rejection; consumers import the sole definitions. |
| BASE-60, BASE-61, BASE-62, BASE-63, BASE-64, BASE-65 | Error policy and cold formatting | Raise/catch every generic damage and base-local reason without matching strings; audit damage enum for domain terms; assert unknown-kind and missing mappings; no shared Gyldan base class; instrument success for zero diagnostic construction. |

Testing source checks inspect syntax rather than regular-expression brace
counts: every `if`, `else`, loop and `do` body is compound; attributes remain
with their declaration; every platform source is included in the inventory.
Base's only platform section is the CRC-32C instruction header, selected by the
include path rather than by a conditional; the source-rule check covers every
platform directory. Actual tests on all three supported targets remain
implementation work; a syntax audit is not a claim that Linux or Windows
binaries have already run.

## Implementation sequence and completion

1. Define shared/base-local reason enums, semantic-number machinery, the unsigned
   concept and checked quantities. Test named factories, false zero-divisibility,
   overflow and negative compile fixtures before consumers adopt the headers.
2. Implement constexpr UUID value construction, case-insensitive parsing,
   lowercase text/order/hash and the ascending v4 counting source. Publish the
   source handshake to files without adding an OS dependency here.
3. Implement bytes and nominal fixed-width fields. Establish exact layout,
   default zero, mapped-value lifetime handoff, conversion gates, operators and
   verified single-access capability checks before freezing golden byte vectors
   with consumers. Unsupported width instantiations must fail at compile time.
4. Implement checksums and validate against independent standard vectors,
   including incremental boundary cases.
5. Define storage schemas and their completeness audit with store, generations
   and testing; verify pointer-free and noncopyable examples before accepting
   consumer node types.
6. Run isolated and aggregate header checks, GoogleTest suites and syntax checks
   on the supported build matrix. Check consumers use the same shared types.

Completion means every BASE requirement has an acceptance result, all consumers
can include the selected primitives without a compiled base library, no OS or
storage/model dependency has appeared, and no success-path diagnostic allocation
remains. No base feature is marked deferred by the requirements.

The width-tag and schema interfaces need provider-consumer compilation
handshakes; the required error categories already have complete mappings here.
BASE-42's spelling distinction uses the stated nominal-tag interpretation
because a typedef cannot preserve its source spelling. BASE-44's target
capability verification remains implementation work, with no relaxation of its
one-instruction requirement. These questions authorize neither external
dependency changes nor postponement of address, width, alignment or overflow
checks.
