# gyldan-bigint

One type, `gyldan::bigint::BigInt`: a signed integer of any size, held
exactly. It is header-only C++23 and depends on nothing but the standard
library. See [the requirements](dev-docs/REQUIREMENTS.md) and
[the design](dev-docs/DESIGN.md).

```cpp
#include "gyldan/bigint/bigint.h"

using gyldan::bigint::BigInt;

const BigInt big = BigInt::parse("1606938044258990275541962092341162602522202993782792835301376");
big > BigInt::from_int64(0);               // true
big.compare(std::ldexp(1.0, 200));         // std::partial_ordering::equivalent, exactly
big.to_int64();                            // std::nullopt: it does not fit
big.negated().to_string();                 // "-1606938044258990275541962092341162602522202993782792835301376"
big.stored_magnitude();                    // most significant byte first, for stored records
```

| Call | Result |
| --- | --- |
| `BigInt()` | Zero. |
| `from_int64`, `from_uint64` | A value from a 64-bit integer. |
| `from_magnitude(sign, bytes)` | From a sign and magnitude bytes, least significant first: the language and key interchange form. |
| `from_stored_magnitude(sign, bytes)` | From a sign and magnitude bytes, most significant first: the stored form. |
| `from_double(d)` | The integer a double holds. Throws `InvalidDouble` (a `std::domain_error`) for NaN, an infinity or a fraction. |
| `parse(text)` | An optional `+` or `-`, then ASCII digits. Throws `InvalidDecimal` (a `std::invalid_argument`) otherwise. |
| `sign()`, `is_zero()` | The sign; zero is non-negative. |
| `magnitude()`, `stored_magnitude()` | The magnitude bytes in each order, with no redundant zero bytes; empty for zero. |
| `to_int64()` | The value, if it is within the signed 64-bit range. |
| `to_string()` | The one decimal form. |
| `negated()` | The only arithmetic. |
| `==`, `<=>` | Exact total order. |
| `compare(double)` | Exact comparison with a double; unordered against NaN. |

Both errors carry a `reason()` enum (`DecimalFault`, `DoubleFault`), so a
caller never parses a message.

## Layout

| Path | What it holds |
| --- | --- |
| `include/gyldan/bigint/bigint.h` | The public type. Include this. |
| `include/gyldan/bigint/sign.h`, `errors.h` | `Sign`, the conversion errors and their reasons. |
| `include/gyldan/bigint/detail/` | The value over a storage binding, magnitude primitives, decimal and binary-double conversion. Not an interface. |
| `tests/` | GoogleTest suites, an independent decimal reference, a failing-allocator binding, the source-rule check and the consumer checks. |
| `tests/consumer/` | A minimal consumer project, built against the installed package and through `add_subdirectory` by the test suite. |
| `.github/workflows/ci.yml` | The hosted CI matrix. |

The layout follows the workspace
[environments and repository layout standard](../dev-docs/CPP_ENVIRONMENTS_AND_REPO_LAYOUT_STANDARD.md).

## Build and test

CMake 3.25 or later and a C++23 compiler; compiler extensions are off. The
shared presets build, test and check consumers in one step:

```sh
cmake --workflow --preset debug
cmake --workflow --preset release
cmake --workflow --preset sanitize      # Linux and macOS: Debug with ASan and UBSan
```

Each configures into `build/<preset>-<host system>`, such as
`build/debug-Windows` or `build/debug-Linux`, so Windows and WSL can build the
same checkout side by side. The presets use the host's default generator (Unix
Makefiles on Linux and macOS, Visual Studio on Windows, which needs no
developer prompt) and default compiler. Choose others through the environment,
for example `CXX=g++-14` or `CMAKE_GENERATOR=Ninja`; a build directory keeps
what it was first configured with, so add `--fresh` to the workflow command to
switch. Machine-specific settings belong in an ignored `CMakeUserPresets.json`.

GoogleTest is a test dependency only. An installed package is used when CMake
finds one. Downloading the pinned release (v1.17.0) happens only when
`GYLDAN_BIGINT_FETCH_GOOGLETEST` is on, as the presets set it; that needs git
and network access on first configure. Without the presets, either install
GoogleTest, pass `-DGYLDAN_BIGINT_FETCH_GOOGLETEST=ON`, or turn the tests off
with `-DGYLDAN_BIGINT_BUILD_TESTS=OFF`.

The suite includes two consumer checks: `Consumer.package` installs the build
to a private prefix and builds `tests/consumer` with `find_package`, and
`Consumer.subdirectory` builds it with `add_subdirectory`. Both use the same
generator, compiler and flags as the build, and fail if any test target or
download reaches the consumer.

## Install

```sh
cmake --workflow --preset release
cmake --install build/release-Linux --prefix /path/to/prefix
# Windows: cmake --install build/release-Windows --config Release --prefix C:/path/to/prefix
# macOS:   build/release-Darwin
```

This installs the headers, the `gyldan::bigint` target and the package
configuration and version files under `share/cmake/gyldan-bigint`.

## Use from another CMake project

```cmake
find_package(gyldan-bigint 0.1 CONFIG REQUIRED)    # installed; or add_subdirectory(gyldan-bigint)
target_link_libraries(your_target PRIVATE gyldan::bigint)
```

```cpp
#include <gyldan/bigint/bigint.h>

const auto value = gyldan::bigint::BigInt::parse("-42");
```

Tests and install rules are on only when this is the top-level project
(`GYLDAN_BIGINT_BUILD_TESTS`, `GYLDAN_BIGINT_INSTALL`), so a consumer never
builds the tests or downloads GoogleTest.

## Compatibility

Hosted CI (`.github/workflows/ci.yml`) runs Debug and Release, including both
consumer checks, on the jobs below; it has not run yet. The C++ used needs only
C++20-era standard-library facilities under a C++23 switch (ranges algorithms,
three-way comparison, `std::span`, `std::countr_zero`), which every listed
compiler provides.

| CI job | Compiler | Real-machine counterpart |
| --- | --- | --- |
| `ubuntu-24.04` | GCC 14, CMake 3.25.2 (the minimum) | WSL |
| `ubuntu-24.04` | Clang 18, plus a separate ASan + UBSan job | WSL |
| `ubuntu-24.04-arm` | GCC 14 | `zt-rpi` |
| `macos-15` | Apple Clang (runner default Xcode) | `macOS` |
| `windows-2025` | MSVC (Visual Studio 2022) | Windows development machine |

Real-machine results, 16 November 2026, each with the debug, release and (not
on Windows) sanitize workflows, 43 tests each. Windows and WSL built the same
checkout of the workspace in place, WSL through its 9p mount of the Windows
drive; `zt-rpi` and `macOS` built a staged copy in `/tmp`.

| Host | OS, architecture | Compiler | CMake | Result |
| --- | --- | --- | --- | --- |
| Windows | Windows 11, x86-64 | MSVC 19.44 (VS 2022 Build Tools 17.14) | 3.31 | debug, release pass |
| WSL, mounted workspace | Ubuntu 26.04, x86-64 | GCC 14.3 | 3.25.2 | debug, release pass |
| WSL, mounted workspace | Ubuntu 26.04, x86-64 | Clang 18.1.8 | 4.2.3 | debug, release, sanitize pass |
| `zt-rpi` | Debian 13, aarch64 (Raspberry Pi 5) | GCC 14.2 | 3.31.6 | debug, release, sanitize pass |
| `macOS` | macOS 26.6, arm64 | Apple clang 21.0 (Xcode 26.4.1, CLT 27) | 3.31.10 | debug, release, sanitize pass |

The same checks run on every configured local platform at once with the
workspace runner [gyldan-gci](../gyldan-gci/README.md), from this directory:

```sh
gyldan-gci --platforms wsl-gcc,wsl-clang,rpi,macos-arm,macos-x86,win11-x64-ntfs --parallel
```

It sends one snapshot of the working tree, including uncommitted changes, to
each platform, checks the compiler CMake actually selected against the private
`~/.gci/config.yml`, then builds, tests and installs the debug and release
presets. On 16 November 2026 all seven configured platforms passed in 2 min 12 s:

| Platform | Compiler | Target | Note |
| --- | --- | --- | --- |
| `wsl-gcc` | GCC 14.3.0 | x86-64 | |
| `wsl-clang` | Clang 18.1.8 | x86-64 | |
| `rpi` | GCC 14.2.0 | aarch64 | |
| `macos-arm` | Apple clang 21.0.0 | arm64 | |
| `macos-x86` | Apple clang 21.0.0 | x86-64 | emulated through Rosetta, not native Intel |
| `win11-x64-ntfs` | MSVC 19.44.35228 | x64 | |
| `win10-x64-ntfs` | MSVC 19.33.31630 | x64 | an older Visual Studio 2022 toolset |

Differences from the CI jobs, which stay authoritative for their environments:

- WSL runs Ubuntu 26.04 rather than 24.04, so its GCC 14 is 14.3 and its
  Clang 18 uses the newer system libstdc++. Building on the 9p mount takes
  about ten times as long as on WSL's own filesystem, but tests the real
  workspace, which no hosted job can.
- `zt-rpi` runs Debian's GCC 14.2 and distribution, not Ubuntu's.
- `macOS` has a newer Apple toolchain (Apple clang 21) than the
  `macos-15` runner's default Xcode; no matching older toolchain is installed
  on the Mac.
- Windows has no sanitizer run; the CI matrix has none for MSVC either.

On the Mac, CMake is a uv tool (`uv tool install "cmake>=3.31,<3.32"`), as
macOS ships none.
