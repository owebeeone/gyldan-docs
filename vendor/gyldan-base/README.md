# gyldan-base

The vocabulary every other gyldan repository shares: numbers that carry their
meaning, the one UUID type, bytes and checksums, numbers with a fixed byte
order for stored layouts, the rule for what may be placed in store memory, and
the one shared error. Header-only C++23, depending on nothing but the standard
library and, for CRC-32C instructions, the compiler's intrinsics and the query
whether the processor has them: `cpuid`, or on Linux AArch64 the C library's
`getauxval` (BASE-1). See [the requirements](dev-docs/REQUIREMENTS.md) and
[the design](dev-docs/DESIGN.md).

Base names no idea of the model and none of storage (BASE-3). In particular it
holds no reference or pointer type: what a structure holds in place of a plain
value is defined by gyldan-store (BASE-51), and a segment pointer by
gyldan-generations. Base supplies what those build on: the typed-number
machinery an index key uses, fixed-order numbers, the plain-value and
store-object rules, and `Damaged`.

```cpp
#include <gyldan/base/byte_codec.h>
#include <gyldan/base/fixed.h>
#include <gyldan/base/uuid.h>

namespace base = gyldan::base;

constexpr base::Uuid identity = base::Uuid::parse("c232ab00-9414-11ec-b3c8-9f6bdeced846");  // at compile time

struct Header {                    // the layout of the same struct of built-in integers
    base::FixedU32 magic;          // big-endian on every machine
    base::FixedU16 version;
    base::FixedU16 flags;
    base::FixedU64 length;
};

base::Bytes record;
base::write<base::WireU32>(record, base::ByteOffset::zero(), std::uint32_t{0xcafebabe});
base::write_uuid(record, base::ByteOffset::at(4), identity);
const auto offset = base::ByteOffset::at(5).aligned_up(base::Alignment::word());   // 8; overflow throws
```

## What is here

| Header | Supplies | Requirements |
| --- | --- | --- |
| `number.h` | `TypedNumber`, `NumberAccess`, `UnsignedTypedNumber` | BASE-10 to 12, 14, 16 |
| `byte_quantity.h` | `ByteCount`, `ByteOffset`, `Alignment` (and `Basic…<R>` over any representation) | BASE-13 to 15, 17, 18 |
| `uuid.h`, `uuid_source.h` | `Uuid`, `std::hash<Uuid>`, `UuidSource`, `CountingUuidSource` | BASE-20 to 26 |
| `bytes.h`, `byte_codec.h` | `Bytes`, `ByteView`, `view_of`, `append`; `read<Tag>`, `write<Tag>`, `read_uuid`, `write_uuid` | BASE-30, 32, 33 |
| `crc32c.h`, `sha256.h` | `Crc32c` and `Checksum32`; `Sha256` | BASE-31 |
| `wire.h`, `fixed.h` | width tags `WireU8` … `WireI64`, `Lossless`; `Fixed<Tag>` and `FixedU8` … `FixedI64` | BASE-40 to 48 |
| `plain_value.h`, `store_object.h` | `PlainValue`; `StoreObject` and `holds_no_address` | BASE-50, 51 |
| `error.h` | `Damaged` and `Damage`; `InvalidArgument` and `ArgumentFault` | BASE-60 to 65 |
| `detail/` | host checks, integer rules and the portable CRC-32C parts. Not an interface. | BASE-46 |
| `platforms/<name>/…/detail/crc32c_hardware.h` | the CRC-32C instructions of one compiler and target. Not an interface. | BASE-31 |

The production UUID source, which takes entropy from the operating system,
belongs to gyldan-files (BASE-24).

### Choices made within the requirements

- **Widths are named by tag** (`Fixed<WireU64>`, `read<WireU32>`), as the
  design proposes: `std::uint64_t` is only another name for a platform type
  such as `unsigned long`, so a template over integer types could not refuse
  `long` (BASE-42). Use the aliases `FixedU16`, `FixedU32`, `FixedU64`.
- **Character types are not numbers.** `char`, `wchar_t` and `char8_t` to
  `char32_t` are refused as a conversion source (BASE-43), because the
  signedness of `char` differs between platforms. `std::int8_t` and
  `std::uint8_t` are numbers. Likewise a typed number is represented by an
  unsigned integer type that is neither `bool` nor a character type.
- **`NumberAccess::make<Number>(value)`** makes a number back through the
  number's own private `from_representation`, so `Alignment` validates there
  too, and a number whose author defines none cannot be made at all. See the
  comment at the top of `number.h` for the pattern.
- **`StoreObject`** is the requirement's traits plus `holds_no_address`, which
  refuses pointers, references, member pointers, `std::nullptr_t`,
  `std::span`, `std::basic_string_view`, `std::reference_wrapper` and arrays
  of them. C++ cannot list a class's members, so a repository whose class
  holds an address (a runtime reference) specialises `holds_no_address` to
  false for it. Base cannot list gyldan-store's types, so the design's list of
  approved reference wrappers is replaced by this opt-out point. That every
  member of a stored class is free of addresses remains its author's
  obligation.
- **`CountingUuidSource::continuing_after(uuid)`** starts a source after a
  given UUID, so carries and exhaustion can be tested without counting 2^122.
- **`Sha256::add` can refuse** a message longer than SHA-256 allows (more
  than 2^61 bytes), and `finish()` is `const`: it finishes a copy, as the
  design proposes.
- **CRC-32C uses the processor's instructions where it has them**: SSE4.2's
  `crc32` on x86-64 and the CRC32 extension on AArch64, which update the same
  register as the software tables, so every checksum is identical. Long input
  runs in three lanes at once (8 KiB lanes, then 256-byte lanes), joined by
  zero-run tables computed at compile time. The build includes exactly one
  `platforms/<name>` directory: `x86_64-msvc`, `x86_64-gnu` (GCC or Clang),
  `aarch64-linux`, `aarch64-darwin`, or `software` for any other compiler or
  target and for a build of several macOS architectures at once; CMake prints
  its choice. The processor is asked once per process: through `cpuid` on
  x86-64, and on Linux AArch64 through the hardware capabilities the kernel
  gives the process (`getauxval`, which makes no system call). Constant
  evaluation always uses the software update.
- **NumberAccess is used only at representation boundaries** (`number.h`,
  `byte_quantity.h`, `byte_codec.h`, `crc32c.h`) and in tests. A source-rule
  test enforces this, together with the rule against preprocessor
  conditionals.

## Build and test

CMake 3.25 or later and a C++23 compiler; compiler extensions are off.

```sh
cmake --workflow --preset debug
cmake --workflow --preset release
cmake --workflow --preset sanitize      # Linux and macOS: Debug with ASan and UBSan
```

Each configures into `build/<preset>-<host system>`, using the host's default
generator and compiler; set `CXX` or `CMAKE_GENERATOR` to choose others, and
add `--fresh` to switch an existing build directory. GoogleTest is a test
dependency only: an installed package is used if CMake finds one, and the
pinned v1.17.0 is downloaded only when `GYLDAN_BASE_FETCH_GOOGLETEST` is on,
as the presets set it.

The suite also checks every header alone and in two translation units, the
source rules, that successful operations allocate nothing (BASE-62), and two
consumers: the installed package through `find_package` and the source tree
through `add_subdirectory`.

## Install

```sh
cmake --workflow --preset release
cmake --install build/release-Linux --prefix /path/to/prefix
```

```cmake
find_package(gyldan-base 0.1 CONFIG REQUIRED)    # or add_subdirectory(gyldan-base)
target_link_libraries(your_target PRIVATE gyldan::base)
```

## Compatibility

On 16 November 2026, [gyldan-gci](../gyldan-gci/README.md) ran the debug and
release presets, 79 tests each including both consumer checks, on every
configured platform:

| Platform | Compiler | Target |
| --- | --- | --- |
| `wsl-gcc` | GCC 14.3.0 | x86-64 |
| `wsl-clang` | Clang 18.1.8 | x86-64 |
| `rpi` | GCC 14.2.0 | aarch64 |
| `macos-arm` | Apple clang 21.0.0 | arm64 |
| `macos-x86` | Apple clang 21.0.0 | x86-64, emulated through Rosetta |
| `win11-x64-ntfs` | MSVC 19.44 | x64 |
| `win10-x64-ntfs` | MSVC 19.33 | x64 |

The sanitize preset passed with GCC 14 and Clang 18 in WSL on the mounted
workspace, with GCC 14 on `zt-rpi` and with Apple clang 21 on `macOS`.
GCC 14 in WSL also passed with CMake 3.25.2, the declared minimum.

**BASE-44, one load and one store.** A `FixedU64` read and write compiled at
`-O2` (MSVC `/O2`) are exactly one 64-bit load or store and a byte swap with
every compiler above: `movq`/`bswap` (GCC 14, Clang 18, x86-64), `mov`/`bswap`
(MSVC 19.44, x64), `ldr`/`rev` and `rev`/`str` (GCC 14 aarch64, Apple clang 21
arm64). Compilation also refuses any width that is not always lock-free, is
wider than a pointer, or needs a stricter alignment for atomic access than
the integer has.

Hosted CI (`.github/workflows/ci.yml`) has the same matrix as gyldan-bigint
and has not run yet.
