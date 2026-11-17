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

Files currently refuses the durable recursive-directory operation needed by
native creation on Windows. The Python exception can expose:

```text
operation == "sync_folder"
unsupported_capability == True
```

Creating a directory by hand does not establish the missing durability
capability. The plugin does not weaken the requirement or silently substitute
Memory. Windows opening and model operations on an existing compatible native
database are a separate, exercised surface.

For a new database, use a supported Linux/macOS creation environment. Do not
infer a general cross-machine database-copy or live-sharing procedure from that
advice; file transport, consistency and compatibility require their own verified
operational procedure.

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
