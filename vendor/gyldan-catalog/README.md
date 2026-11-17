# gyldan-catalog

Header-only C++23 catalog over gyldan-files. Link the CMake target
`gyldan::catalog` and include `<gyldan/catalog/catalog.h>`.

Catalog provides bounded common-header encoding/decoding, kind-owner callback
registration, portable naming, immutable full-folder observations, database
selection, ancestry and role diagnostics, identity-revalidated lookup, staged
creation, and conservative administrative leftover enumeration. Disk and memory
use the same implementation through `Catalog<Traits>`.

Catalog performs no OS calls, symlink checks, body reads, mappings, replay,
repair, locking or deletion. Shared supplies the private-format readers and
chooses recovery policy. Lock helpers return names only. Creation delegates
publication, durability and cleanup entirely to Files. Leftover administration
requires the caller's writer exclusion and creator quiescence.

- [API contract](dev-docs/API.md): types, operations and ownership rules.
- [Common header](dev-docs/COMMON_HEADER.md): wire layout and validation order.
- [Golden examples](dev-docs/HEADER_EXAMPLES.md): independent codec fixtures.
- [Files integration](dev-docs/FILES_INTEGRATION.md): public binding and the
  staging-name and Windows portability fixes completed as catalog work.
- [Validation](dev-docs/VALIDATION.md): checks and remaining limitations.
- [Requirements](dev-docs/REQUIREMENTS.md) and [design](dev-docs/DESIGN.md).

Production dependencies are gyldan-base and gyldan-files only. Tests use
GoogleTest through gyldan-testing. Production has no compiled catalog library;
applications using native Files additionally link `gyldan::files_native`.

Build from this member with sibling dependency checkouts (or set
`GYLDAN_DEPENDENCY_ROOT` to a bundle containing those checkouts):

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Installed-package users call `find_package(gyldan-catalog CONFIG REQUIRED)`.
Subdirectory users disable `GYLDAN_CATALOG_BUILD_TESTS` as appropriate and
link the same exported target. Release and sanitizer presets are supplied.

For parallel real-machine tests from the workspace:

```sh
gyldan-gci --repo gyldan-catalog \
  --dependency gyldan-base=gyldan-base \
  --dependency gyldan-files=gyldan-files \
  --dependency gyldan-testing=gyldan-testing \
  --platforms rpi,win11-x64-ntfs,win10-x64-ntfs,macos-arm,macos-x86,wsl-gcc,wsl-clang \
  --parallel
```

Host credentials and toolchain details remain in the private GCI configuration.
No scratch directory is copied or required. The probe informed the discriminator
and staging principles; its old layouts are not the selected common format.
