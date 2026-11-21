# gyldan-base: requirements

Status: 16 November 2026. Requirements, with proposed interfaces. A signature
marked *proposed* is a starting point, not a decision.

## Purpose

gyldan-base is the vocabulary every other gyldan repository shares: numbers
that carry their meaning, the one UUID type, bytes and checksums, numbers with
a fixed byte order for file layouts, and the rule for what may be placed in
store memory.

It exists so that two repositories with nothing else in common, for example
[gyldan-catalog](../../gyldan-catalog/dev-docs/REQUIREMENTS.md) and
[gyldan-core](../../gyldan-core/dev-docs/REQUIREMENTS.md), use the same types
for the same things.

## Where it sits

- **Uses:** the C++ standard library and, for CRC-32C only, the compiler's
  CRC-32C intrinsics and the query whether the processor has them (BASE-1).
- **Used by:** gyldan-store, gyldan-generations, gyldan-bplus-tree,
  gyldan-grow-list, gyldan-radix-map, gyldan-object-table, gyldan-files,
  gyldan-catalog, gyldan-journal, gyldan-mapped, gyldan-core, gyldan-engine,
  gyldan-memory, gyldan-shared and gyldan-testing. See
  [the repository map](../../dev-docs/repo-map.md).
- **Rules for the code:**
  [C++ coding standards](../../dev-docs/CPP_CODING_STANDARDS.md).

## Requirements

### General

- **BASE-1.** It depends on nothing but the C++ standard library, with one
  exception for CRC-32C (BASE-31): the compiler's intrinsics for the
  processor's CRC-32C instructions, and the query whether the processor has
  them. That query is `cpuid` on x86-64, and on Linux AArch64 the C library's
  `getauxval`, which reads the hardware capabilities the kernel gave the
  process when it started. It makes no operating-system call and opens no
  file.
- **BASE-2.** It is header-only. A test includes only what it tests.
- **BASE-3.** It names no idea of the model (concept, instance, property,
  layer) and no idea of storage (segment, generation, journal).
- **BASE-4.** Nothing here is a second way to do something. gyldan has one
  UUID type, one set of fixed-order numbers and one checksum of each kind,
  and they are here.

### Typed numbers

- **BASE-10.** It supplies the machinery for a typed number: a number that is
  its own type, compares only with its own type, and converts to or from a
  built-in integer only where its author allows.
- **BASE-11.** A typed number has no public way to read its representation.
  The representation is reachable only through one named access type, by code
  that packs the number into stored bytes, passes it to the operating system,
  or indexes a structure by it.
- **BASE-12.** Each typed number has only the operations that mean something
  for it. The machinery supplies comparison and nothing else; the number's
  author adds the rest.
- **BASE-13.** It defines the typed numbers that more than one repository
  needs and that belong to none of them: a count of bytes, a byte alignment,
  and a byte offset. Every other typed number is defined by the repository
  that owns its meaning.
- **BASE-14.** The representation of a typed number is a template parameter,
  so that a test can use a narrow one to reach wrap-around.
- **BASE-15.** A byte count and a byte offset are each made from a built-in
  integer by a named call, and by no implicit conversion.
- **BASE-16.** It supplies a concept for a typed number over an unsigned
  integer. A structure that is indexed by a typed number requires that
  concept, and reads the number and makes one back through the access type of
  BASE-11.
- **BASE-17.** No byte count is a multiple of a zero count. The question is
  answered no, with no division.
- **BASE-18.** Adding two byte counts, adding a count to an offset, aligning
  an offset upwards, and making a count from a number of kibibytes or
  mebibytes are each refused, with a named reason, when the result does not
  fit the representation. None wraps.

### UUIDs

- **BASE-20.** It defines the one UUID type: 16 bytes, with the text form
  8-4-4-4-12 in hexadecimal, a nil value, a total order and a hash. The order
  is the order of the bytes. Text is always written in lowercase.
- **BASE-21.** Parsing accepts hexadecimal digits in either case. It refuses,
  with a named reason, anything else that is not exactly the text form:
  another length, a dash missing or out of place, or any other character.
- **BASE-22.** It defines what a source of new UUIDs must provide, as a
  concept, so that every user of UUIDs takes the source as a parameter.
- **BASE-23.** It supplies a counting source that gives UUIDs in a fixed,
  repeatable order, for tests. It never gives the nil UUID, it gives each
  UUID once, in ascending order, and two new counting sources give the same
  sequence. Its UUIDs have the form of version 4.
- **BASE-24.** A source for production takes each UUID from the operating
  system's entropy, and a process made by `fork` never repeats its parent's
  UUIDs. Because BASE-1 forbids operating-system calls here, that source is
  supplied by [gyldan-files](../../gyldan-files/dev-docs/REQUIREMENTS.md).
- **BASE-25.** The UUID type is plain data of exactly 16 bytes, with the
  alignment of a byte and no padding. Its bytes are in the order of the text
  form on every machine. So it is valid, as it is, as a property of a file's
  header and as a plain value in store memory (BASE-50).
- **BASE-26.** A UUID can be made at compile time, from its bytes or from its
  text, so that an identity fixed in code is a constant and costs nothing when
  a program starts. The type holds a UUID of any version: only a new UUID
  from a source has the form of version 4.

### Bytes and checksums

- **BASE-30.** It defines the type for a growable run of bytes and the type
  for a read-only view of bytes.
- **BASE-31.** It supplies CRC-32C and SHA-256 over a view of bytes, each
  usable in one call and incrementally.
- **BASE-32.** It supplies reading and writing of 8, 16, 32 and 64-bit numbers
  and of UUIDs at a position in a run of bytes, in the byte order of BASE-40.
  A read past the end of the view is refused with a named reason, not
  undefined.
- **BASE-33.** It supplies a read-only view of the bytes of a piece of text,
  and appending a view of bytes to a growable run.

### Numbers with a fixed byte order

- **BASE-40.** It supplies fixed-width number types whose bytes are in one
  byte order on every machine: big-endian. Every number gyldan stores is in
  that order: in the headers of files, in the journal, and in the words a
  structure keeps in store memory. Because the order is the same everywhere,
  nothing stored records a byte order, nothing checks one, and nothing is
  refused for one.
- **BASE-41.** Such a type is plain data with the size and the alignment of
  the integer it holds, and no padding. A header written with these types
  therefore has the layout of the same header written with built-in integers.
  It is valid in mapped bytes as they are: bytes that no code constructed are
  read as the number they hold.
- **BASE-42.** Only the fixed-width integer types are accepted. A
  platform-sized type such as `long` is refused at compile time.
- **BASE-43.** A conversion into such a type that could lose a value is
  refused at compile time, judged by type alone. Refused are: a `bool`; a
  signed type into an unsigned one; an unsigned type into a signed one that is
  not strictly wider; and any type into a narrower one. A literal is judged by
  its type too, so an unsigned number takes an unsigned literal.
- **BASE-44.** A read of a fixed-order number is exactly one load of its
  bytes, and a write is exactly one store: never torn, split or merged. A
  target that cannot do this in one instruction, because the number is wider
  than the machine's word or cannot be accessed without a lock, is refused at
  compile time. This gives no ordering between threads: a fixed-order number
  is not a way to synchronise, and copying a whole one is an ordinary copy.
- **BASE-45.** A fixed-order number offers compound assignment (`+=`, `-=`,
  `*=`, `/=`, `%=`, `&=`, `|=`, `^=`, `<<=`, `>>=`), `++` and `--`. The
  right-hand operand of all but the shifts follows BASE-43. Addition,
  subtraction, multiplication, `++` and `--` wrap modulo 2^N, for signed types
  too. Each is one load and one store, not one indivisible update.
- **BASE-46.** A host whose byte is not eight bits, or whose byte order is
  neither big-endian nor little-endian, is refused at compile time.
- **BASE-47.** A fixed-order number gives its encoded bytes, most significant
  first, and is set from them, each with one load or one store.
- **BASE-48.** A fixed-order number converts to the integer type it holds. It
  is made or assigned from any integer, or any other fixed-order number, whose
  type converts without loss (BASE-43). One made with no value holds zero.

### Plain values

- **BASE-50.** It defines, as concepts, what may be placed in store memory:
  - a plain value: trivially copyable and standard layout, needing no
    stricter alignment than a word of eight bytes;
  - a store object: standard layout and trivially destructible, holding no
    address of its own or of anything else.

  A type that does not meet the concept it is used under is refused at compile
  time.
- **BASE-51.** These concepts are the only place those rules are written.
  Every data structure and every store uses them. Where a structure holds a
  stored reference in place of a plain value, the reference is defined by
  [gyldan-store](../../gyldan-store/dev-docs/REQUIREMENTS.md), not here.

### Errors

- **BASE-60.** Every error type in gyldan carries a named reason that a caller
  or a test can ask for. No caller has to read a message to learn what
  happened.
- **BASE-61.** It defines the one error that many repositories share: stored
  bytes that are not what this code wrote. Every other error is defined by
  the repository that raises it.
- **BASE-62.** Building an error's message costs nothing unless the error is
  raised.
- **BASE-63.** The shared error's reasons say what is wrong with the bytes,
  not what the bytes hold, so that they mean the same in every repository:
  the bytes end early; the bytes are not the kind of thing their place holds,
  or are of a kind or version that is not known; a value is outside what its
  place allows; a value is not in its one form; contents do not match their
  checksum; bytes follow the end; two parts that must agree do not; a value
  that must be present is absent. A repository that has to say more defines
  an error of its own.
- **BASE-64.** gyldan-base's own refusals are one error, an invalid argument,
  with a named reason for each: an alignment that is not a power of two; a
  distance that runs downwards; a result that does not fit (BASE-18); text
  that is not a UUID (BASE-21); and a read past the end of a view (BASE-32).
- **BASE-65.** No reason of the shared error names what a repository stores.
  A repository reports its own damage with the reason that describes the
  bytes, and states in its own requirements which reason each case gives:
  bytes that are not the object their place holds give the reason for an
  unknown kind, and a null or an empty place where a value is required gives
  the reason for an absent value.

## Interface (proposed)

Namespace `gyldan::base`.

```cpp
// ---- typed numbers
struct NumberAccess;                      // the one way to a representation

template<class Derived, std::unsigned_integral Representation>
class TypedNumber {
public:
    friend constexpr bool operator==(const Derived&, const Derived&) noexcept;
    friend constexpr std::strong_ordering operator<=>(const Derived&, const Derived&) noexcept;
protected:
    constexpr explicit TypedNumber(Representation value) noexcept;
    constexpr Representation raw() const noexcept;   // for Derived's own operations
};

struct NumberAccess {
    template<class Derived, class Representation>
    static constexpr Representation raw(const TypedNumber<Derived, Representation>&) noexcept;
    template<class Number, class Representation>
    static constexpr Number make(Representation value) noexcept;
};

// A typed number over an unsigned integer (BASE-16): what a structure
// indexed by a typed number requires of its key.
template<class Number>
concept UnsignedTypedNumber = requires(const Number& number) {
    { NumberAccess::raw(number) } -> std::unsigned_integral;
};

class Alignment : public TypedNumber<Alignment, std::uint64_t> {
public:
    template<class T> static constexpr Alignment of() noexcept;
    static constexpr Alignment word() noexcept;                  // eight bytes
    static constexpr Alignment bytes(std::uint64_t power_of_two);  // throws InvalidArgument otherwise
    friend constexpr Alignment stricter(Alignment, Alignment) noexcept;
};

class ByteCount : public TypedNumber<ByteCount, std::uint64_t> {
public:
    template<class T> static constexpr ByteCount of() noexcept;
    static constexpr ByteCount zero() noexcept;
    static constexpr ByteCount bytes(std::uint64_t count) noexcept;       // BASE-15
    static constexpr ByteCount kibibytes(std::uint64_t count);            // throws InvalidArgument (BASE-18)
    static constexpr ByteCount mebibytes(std::uint64_t count);            // throws InvalidArgument (BASE-18)
    constexpr bool is_zero() const noexcept;
    constexpr bool is_multiple_of(ByteCount unit) const noexcept;         // no, for a zero unit
    friend constexpr ByteCount operator+(ByteCount, ByteCount);           // throws InvalidArgument (BASE-18)
};

class ByteOffset : public TypedNumber<ByteOffset, std::uint64_t> {
public:
    static constexpr ByteOffset zero() noexcept;
    static constexpr ByteOffset at(std::uint64_t bytes_from_start) noexcept;   // BASE-15
    constexpr bool is_aligned(Alignment) const noexcept;
    constexpr ByteOffset aligned_up(Alignment) const;                     // throws InvalidArgument (BASE-18)
    friend constexpr ByteOffset operator+(ByteOffset, ByteCount);         // throws InvalidArgument (BASE-18)
    friend constexpr ByteCount distance(ByteOffset from, ByteOffset to);  // throws InvalidArgument if to < from
};

// ---- UUIDs
class Uuid {                              // sizeof 16, alignof 1 (BASE-25)
public:
    using Bytes = std::array<std::uint8_t, 16>;
    constexpr Uuid() noexcept;                                   // nil
    static constexpr Uuid from_bytes(const Bytes&) noexcept;
    static constexpr Uuid parse(std::string_view text);          // digits of either case; throws InvalidArgument
    constexpr const Bytes& bytes() const noexcept;
    constexpr bool is_nil() const noexcept;
    std::string text() const;                                    // lowercase
    friend constexpr auto operator<=>(const Uuid&, const Uuid&) noexcept = default;
};
template<> struct std::hash<gyldan::base::Uuid>;

template<class Source>
concept UuidSource = requires(Source& source) {
    { source.next() } -> std::same_as<Uuid>;
};

class CountingUuidSource {       // repeatable, for tests; never nil, ascending
public:
    Uuid next();
};

// ---- bytes and checksums
using Bytes = std::vector<std::uint8_t>;
using ByteView = std::span<const std::uint8_t>;

ByteView view_of(std::string_view text) noexcept;      // the bytes of a piece of text
void append(Bytes& to, ByteView bytes);

class Crc32c {
public:
    static Checksum32 of(ByteView bytes) noexcept;
    void add(ByteView bytes) noexcept;
    Checksum32 value() const noexcept;
};

class Sha256 {
public:
    using Digest = std::array<std::uint8_t, 32>;
    static Digest of(ByteView bytes) noexcept;
    void add(ByteView bytes) noexcept;
    Digest finish() noexcept;
};

// ---- numbers with a fixed byte order, for file layouts
template<class T>
concept WireInteger = /* exactly the fixed-width integer types (BASE-42) */;
template<class From, class To>
concept Lossless = /* every value of From is a value of To, by type alone (BASE-43) */;

template<WireInteger T>
class Fixed {                             // sizeof and alignof are those of T
public:
    using Encoded = std::array<std::uint8_t, sizeof(T)>;

    constexpr Fixed() noexcept;                                  // zero
    template<Lossless<T> U> constexpr Fixed(U value) noexcept;
    template<WireInteger U> requires Lossless<U, T>
    constexpr Fixed(const Fixed<U>& other) noexcept;
    template<Lossless<T> U> constexpr Fixed& operator=(U value) noexcept;

    constexpr T value() const noexcept;                          // one load
    constexpr operator T() const noexcept;

    constexpr Encoded encoded() const noexcept;                  // most significant byte first
    constexpr void set_encoded(const Encoded&) noexcept;

    // BASE-45: += -= *= /= %= &= |= ^= take an integer or a Fixed that is
    // Lossless into T; <<= and >>= take any integer; ++ and --, before and after.
};
using FixedU16 = Fixed<std::uint16_t>;
using FixedU32 = Fixed<std::uint32_t>;
using FixedU64 = Fixed<std::uint64_t>;

// ---- what may be placed in store memory
template<class T>
concept PlainValue = std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T> &&
                     alignof(T) <= alignof(std::uint64_t);       // a word of eight bytes
template<class T>
concept StoreObject = std::is_standard_layout_v<T> && std::is_trivially_destructible_v<T>;

// ---- the shared error
enum class Damage {
    cut_short,           // the bytes end before what they hold does
    unknown_kind,        // not the kind of thing its place holds, or a kind or version not known
    invalid_value,       // a value outside what its place allows
    not_canonical,       // a value that is not in its one form
    checksum_mismatch,   // contents that do not match their checksum
    trailing_bytes,      // bytes after the end of what was read
    inconsistent,        // two parts that must agree and do not
    missing,             // a value that must be present is absent: a null or an empty place
};
class Damaged : public std::runtime_error {
public:
    Damage reason() const noexcept;
};

// ---- gyldan-base's own refusals
enum class ArgumentFault {
    alignment_not_power_of_two,
    distance_runs_downwards,
    result_does_not_fit,
    not_uuid_text,
    read_past_end,
};
class InvalidArgument : public std::invalid_argument {
public:
    ArgumentFault reason() const noexcept;
};
```

`Checksum32` is a typed number of this repository. The readers and writers of
BASE-32 are free functions over `Bytes` and `ByteView`; their names are not
proposed here.

## Tests required

- Each typed number: that it does not compare with, or convert from, another
  typed number or a built-in integer. These are compile-time checks.
- Byte counts and offsets: made from an integer by the named call; no count a
  multiple of zero; every sum and alignment that does not fit refused with its
  reason, at the largest values the representation holds.
- The concept for a typed number over an unsigned integer: accepted and
  refused types, as compile-time checks.
- `Uuid`: text out and in for random values; uppercase and mixed-case text
  read and written back in lowercase; every malformed text refused; order and
  hash agree with the bytes; size 16 and the alignment of a byte; one made at
  compile time from its bytes and one from its text, of a version other than
  4, each equal to the same UUID made when the program runs.
- The counting source: never nil, ascending, no UUID twice, and the same
  sequence from two new sources.
- Checksums: the published test vectors for CRC-32C and SHA-256; incremental
  use gives the same result as one call.
- Bytes: each width and a UUID written and read back at a position; a read
  past the end refused with its reason; the view of a piece of text; appending
  to a run.
- Fixed-order numbers: the same bytes on a little-endian and a big-endian
  host; size and alignment those of the integer held; encoded bytes out and
  in; zero when made with no value; conversion from a narrower fixed-order
  number.
- Fixed-order numbers, conversions: each accepted and each refused pair of
  types of BASE-43, as compile-time checks.
- Fixed-order numbers, arithmetic: every compound assignment and increment
  against the same operation on a built-in integer, wrap-around included, for
  signed and unsigned types.
- The two concepts of BASE-50: accepted and refused types, as compile-time
  checks, among them a type that needs an alignment stricter than eight bytes.
- Every refusal of BASE-64, by its reason.
- The shared error: raised and caught with each reason of BASE-63, the reason
  read back by name.

## Out of scope

- Any typed number that one repository owns: segment numbers, generation
  numbers, object ids, change numbers.
- Integers of any size:
  [gyldan-bigint](../../gyldan-bigint/dev-docs/REQUIREMENTS.md).
- Byte forms whose order is the values' order:
  [gyldan-key-encoding](../../gyldan-key-encoding/dev-docs/REQUIREMENTS.md).
- The common header of a file:
  [gyldan-catalog](../../gyldan-catalog/dev-docs/REQUIREMENTS.md).

## Settled choices

Choices that need no further decision.

- **New UUIDs are random,** version 4. A UUID fixed in code keeps whatever
  version it was given (BASE-26).
- **One error is shared:** `Damaged` (BASE-61). There is no common base class
  for gyldan's errors.

## Open decisions

None.
