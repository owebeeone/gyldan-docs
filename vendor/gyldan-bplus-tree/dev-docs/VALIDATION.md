# B+ tree implementation validation

17 November 2026. The public headers implement one B+ tree engine over
versioned field slots, with radix-map and independent shared_ptr bindings.
All 30 registered CTest checks pass in Debug and Release across the seven
compiler environments below, with a separate ASan/UBSan pass. Both bindings
and the same captured working-source bundle are exercised on every target.

## Coverage

- Exported typed std::map model with seeded insert/replace/erase, every lookup
  boundary, retained snapshots, complete shrink-to-empty and rebuild. The same
  suite runs over PlainStore/radix, TestStore/radix and SharedStore/shared_ptr.
- Fixed keys without default constructors, a stateless descending comparator,
  nondefault values, fixed/copied reference values and present nulls. Copied
  references resolve differently in a writer and its retained published view.
- Byte keys including empty, embedded zeros, high bytes and a 4 KiB payload.
  Pool hits reuse references; pool and target share each exact key allocation.
  Borrowed reads/seek bounds do not intern. Publication, abandon/retry and
  escaped abandoned/uninstalled handles are exercised across all bindings.
- Domain marker checks reject foreign roots even when two directories reserve
  colliding slot IDs. Tree epochs distinguish unrelated edits from invalidating
  changes, including cursors created while the tree is empty.
- Every injected Store creation point for tested joint pool/target insertion
  and merge/erase cases, plus ordinary allocation failure sweeps. Earlier writer
  work, both roots and reservation cursors survive failures; retries succeed.
  Failed sessions refuse installation. No whole-transaction abandonment is
  used to hide a failed operation.
- Descriptor byte immutability across middle inserts, splits and erase/merge;
  parents-first inspection and search paths; binary/tiny odd/even/default
  capacities; deterministic provider call traces and allocation images.
- StoredRoot and radix StoredState zero initialization, staged preparation,
  joint installation and published round trips. Wrong key headers/lengths,
  descriptor policy/level, occupancy and missing/truncated fields are refused.
  Full scans detect truncated leaf chains. Compile-time checks reject cursor
  borrowing from temporary contexts and persistence of runtime roots.
- SharedObject construction/destruction uses a nonvirtual real C++ test object;
  production descriptors remain address-free, standard layout and trivially
  destructible. Quiet-provider lookups and complete scans allocate no scratch.
- Every public header compiles independently. Shared source-rule checks enforce
  braced control flow and no conditional compilation. Multi-translation-unit
  source consumers build the core without radix; installed consumers run both
  the core and the optional radix package component.

## Platform results

| GCI target | Compiler / architecture | Debug | Release |
| --- | --- | --- | --- |
| rpi | GCC 14.2.0, native Debian ARM64 | 30/30 | 30/30 |
| wsl-gcc | GCC 14.3.0, WSL x86_64 | 30/30 | 30/30 |
| wsl-clang | Clang 18.1.8, WSL x86_64 | 30/30 | 30/30 |
| win11-x64-ntfs | MSVC 19.44.35228.0, Windows 11 x64 | 30/30 | 30/30 |
| win10-x64-ntfs | MSVC 19.33.31630.0, Windows 10 x64 | 30/30 | 30/30 |
| macos-arm | Apple Clang 21, native ARM64 | 30/30 | 30/30 |
| macos-x86 | Apple Clang 21, x86_64 under Rosetta | 30/30 | 30/30 |

The additional `wsl-clang-sanitize` target passes 30/30 with ASan/UBSan and
nonrecovering undefined-behavior checks. Windows/macOS/WSL targets were
dispatched concurrently. The Pi completed its earlier run before taking the
final captured source, avoiding an active-cache collision. Native Intel Mac
hardware is not represented by the Rosetta run.

Evidence in the controller's private run directory:

- Six compiler targets plus sanitizer:
  `~/.gci/runs/20261117-111726-5hu9ffji/summary.json`.
- Final Pi Debug/Release:
  `~/.gci/runs/20261117-112020-p_qq9das/summary.json`.
- Both reports use source manifest
  `b327042d2eb2bea6fa7cba4bfcf831a42f60b68035616c3cc6b4bd4866209fb2`.

The reports contain working-source snapshots, including uncommitted B+ tree
implementation files and explicit base/store/radix/testing dependencies. This
validation record was completed after capture; no implementation/test/build
source changed after that capture. GitHub Actions was not triggered or checked.

## Scope and costs

No provider source changes were needed: radix-map's existing Batch supports
the common operation boundary. The MacBook scratch tree was a behavioral
reference; scratch directories were neither copied nor used as build outputs.

The shipped binding captures field metadata/values in immutable semantic
records. Small metadata is not yet packed inline in radix words. Existing
descriptors and interned bytes stay unchanged; radix copy-on-write and field
record allocation still cost memory. The shared_ptr directory copies its map
for fixture snapshots and is not a performance model for the radix binding.

This validates the generic engine and in-memory allocation providers, not
durable mapped storage, segment rollover, crash recovery, cross-process
publication or reclamation. Pool retention lasts with the domain. Owners must
keep contexts alive and publish or discard State/root sets with their allocator
transaction; the library does not roll back caller-owned runtime variables.
No GitHub Actions run, performance optimum or benchmark claim is made.
