# Working on the C++ and native Python packages

Gyldan is a coordinated multi-repository workspace. Read `AGENTS_GWZ.md` in the
workspace root before changing members. Use gwz for member creation, workspace
status, staging and commits; do not hand-edit `gwz.conf/`.

## Repository layout and consumption

The usual C++ package has root CMake files and presets, public headers under
`include/gyldan/<component>/`, package configuration under `cmake/`, tests under
`tests/`, and engineering records under `dev-docs/`. Ignored `build/` contains
generated output. Keep machine-specific settings outside committed presets.

Most algorithm packages are header-only C++23 interface targets. The native
Files adapter and Core's generated Taut foundation have compiled owners.
Consumers must use exported targets so their transitive requirements and
platform settings remain consistent.

For example, an installed Shared consumer uses:

```cmake
find_package(gyldan-shared CONFIG REQUIRED)
target_link_libraries(my_application PRIVATE gyldan::shared)
```

Include `<gyldan/shared/shared.h>`. Avoid reaching into private implementations
to reproduce file layouts, reference conversions or recovery proofs. Generic
structures obtain pointer/reference operations from the supplied store.

## Configure, build and test

From a component repository with its sibling dependencies available:

```sh
cmake --preset debug
cmake --build --preset debug --parallel 2
ctest --preset debug
```

Use the package's actual presets and README; additional switches can be needed
to include downstream conformance worlds. `release` and supported sanitizer
presets provide separate coverage. Source and installed consumers should be
real checks, not assumptions inferred from building a library target.

For the native Python plugin, wheel validation also checks the selected Python
interpreter/architecture, builds the extension, installs into an isolated
environment and exercises the public installed package. Importing source Python
files alone does not qualify native packaging or the console entry point.

## Testing and GCI have different jobs

`gyldan-testing` supplies reusable helpers inside C++ tests: typed worlds,
named-error assertions, allocation controls and shared CMake/source rules.
It does not connect to remote machines.

`gyldan-gci` snapshots source and dependencies, transfers one content-addressed
input to configured workers, verifies the compiler/architecture and runs normal
configure/build/CTest/install operations. From a component repository:

```sh
gyldan-gci --platforms rpi,win11-x64-ntfs,macos-arm,macos-x86 --parallel
gyldan-gci --platforms wsl-gcc,wsl-clang --sequential
```

Platform names come from private `~/.gci/config.yml`; these example names are not
hard-coded builtins. Keep hostnames, login details, keys, cache paths and exact
tool paths there. The worker does not install toolchains during a test run.

Match local and CI compiler families, versions, architectures, modes and checks.
Install toolchains side by side when needed. Limit both platform concurrency
and compiler jobs on small hosts; several profiles can name the same machine.
SSH failure, missing tools, build errors and timeouts are failures, not skips.

## Review evidence at the right boundary

A meaningful qualification report identifies the source manifest, dependency
revisions, compiler and interpreter, test configuration, actual output, skips
and failures. Debug, Release, sanitizers and installed consumers prove different
things. A probe result is not a replacement for native assembly tests.

Do not attribute an older archived matrix to later edits. The same applies to
generated bindings and documentation examples. Keep semantic failures, native
capability limits and optional future optimization separate in the report.

See [documentation contributions](documentation.md) and
[qualification status](../releases/status.md).
