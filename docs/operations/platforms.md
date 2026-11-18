# Platforms and capabilities

Use a wheel built for the actual Python interpreter, operating system and
architecture. The native plugin requires Python 3.12 or newer. A CPython wheel
is not a pure Python package that can be moved unchanged between architectures.

## Environment coverage

The configured compiler/platform families are:

| Environment | Compiler family | Execution detail |
| --- | --- | --- |
| Windows 11 x86-64 | MSVC | Native Windows; NTFS/ReFS profiles exist |
| Windows 10 x86-64 | MSVC | Separate older toolchain qualification |
| WSL Linux x86-64 | GCC and Clang | Separate compiler and sanitizer profiles |
| macOS ARM64 | Apple Clang | Native Apple Silicon |
| macOS x86-64 | Apple Clang | Current project evidence uses Rosetta on Apple Silicon |
| Raspberry Pi ARM64 | GCC | Native ARM Linux; ext4/XFS/Btrfs fixture qualification |

These names describe test environments. They are not a promise that every
working-tree change has passed every profile. Read the source snapshot and
configuration boundaries in [release status](../releases/status.md).

Rosetta executes x86-64 code on Apple Silicon. It does not establish native
Intel hardware coverage. A filesystem runtime check that reuses verified build
artifacts does not imply an independent primary compilation on that filesystem.

## Windows database creation

The completed Core Py provider baseline still refused the durable recursive-
directory operation needed by Windows fresh creation. Those are the baseline's
sixteen expected skips; they are not evidence of successful fresh creation.

A newer Files implementation has separate local acceptance on local NTFS.
It qualifies the actual directory handle/identity and required synchronization
operation without changing Shared's model, journal format or durability contract.
Its expanded GCI qualification is ongoing and must be read separately from the
2,024-pass provider baseline.

ReFS and unqualified Windows routes, including unqualified remote routes, retain
the strict refusal. An unsupported route can expose:

```text
operation == "sync_folder"
unsupported_capability == True
```

See [Creating a database on Windows ReFS](windows-refs.md) for platform flush
behavior, crash durability limits and the opt-in ReFS path in builds that support it.

Creating a directory by hand does not establish a missing capability. The plugin
does not weaken the requirement or silently substitute Memory. Windows opening
and model operations on an existing compatible native database are a separate,
exercised surface.

Before fresh creation, identify the installed build and actual filesystem. Do
not infer that a newer local NTFS result enables ReFS, remote Windows storage or
every directory permission configuration. Linux/macOS creation also requires
the provider's supported native capabilities. Database transport and live sharing
require their own verified procedures.

## Live-history resource budget

Retained transaction views can pin distinct mapped contexts, with repeated
descriptors for the same physical file. Long live histories therefore need a
suitable process open-file budget. A Mac diagnostic reached 1,054 descriptors
in a 350-step, seven-layer workload, then returned to its initial three on
explicit close while handles were still retained.

The completed Mac/Pi qualification workers inherited an 8,192-descriptor limit.
That setting belongs to those test processes. Gyldan does not silently change an
application's resource limit, and this workload is not accepted at the Mac
shell's default 256 limit. Descriptor sharing across historical contexts remains
a separate scaling improvement.

Close sessions explicitly when their work is finished. The qualified close path
revokes native handle/cursor/history payloads and releases resources even while
Python facades remain referenced; it does not depend on garbage collection.
Repeated-reopen tests bound resource counts relative to their starting point,
rather than asserting an unmeasured literal zero delta.

## Filesystem and process behavior

Native operation requires the Files capabilities used by Shared: mappings,
locking, synchronization, identity observation and the required namespace
operations. A remote share, emulated mount or different filesystem can expose
different capabilities even on the same OS. Preserve the provider's refusal
rather than introducing a force flag around it.

Open sessions belong to their creating process. Create a fresh session in a
child process instead of reusing an inherited one. Keep sink resources alive
through logging shutdown and close database sessions explicitly.

## Building from source

Use CMake 3.25+, a suitable C++23 compiler and matching Python development
headers. Native source builds need the sibling C++ packages or installed CMake
packages. A language-standard switch alone does not prove a compiler's standard
library supports every used facility. Record compiler and interpreter versions
with qualification evidence.

The project is not currently qualified for Python subinterpreters or
free-threaded execution. See the [contributor guide](../contributing/cpp.md)
for matching local and remote build profiles.
