# Implementation and qualification status

Provider baseline reviewed 18 November 2026. Migration qualification added
25 November 2026. Gyldan is in active development. This page
separates available interfaces from the exact source snapshots that have test
evidence. A newer working tree does not inherit an earlier matrix automatically.

The native Core Py adapter is implemented in committed Shared Py `69b7cf7`.
Its final baseline completion is owner-reported here: the completed validation/
handoff addendum was still outside that committed archive at this documentation
update. It must not be silently substituted for a pinned imported report. The
capture identities below identify the qualified runtime inputs separately from
that documentation-delivery state.

## Available interfaces

| Surface | Available scope | Important boundary |
| --- | --- | --- |
| Python application model | YIDL-generated classes, transactions, queries, collections and folder helpers through ObjectHandle/Core Py | Native Shared adapter implemented; use `ObjectHandle(database.get_handle("main"))`; completed captured baseline reported below |
| [Python schema migrations](../reference/migrations.md) | Read-only preflight, guarded publication, live and bulk conversion, local COW migrations and direct-parent merge | Qualified on `main` for alpha. Converter data must come from the record being migrated. |
| [Runtime tree layouts and journal recovery](../operations/recovery-and-backups.md) | Named layouts at creation and full rebuild, automatic recovery of incompatible working copies, advisory file regions | The affected handle needs a supported journal and exclusive recovery authority. |
| Shared administration and low-level CLI | Catalog create/list/open, logging, scripting transactions, concepts, records, folders and historical views | Scripting conveniences remain available alongside the Core Py adapter; child/merge CLI commands are not exposed there |
| C++ Engine/Memory | Model, real storage bindings, queries, history, merges and logical capture/replay | Memory does not provide native file durability |
| C++ Shared | Native factory, journal/mapped assembly, recovery, activation and sealed repair | Functional evidence and physical device power-loss acceptance remain separate |
| Diagnostics | Owned structured capture, category thresholds, native delivery and Python controls | Diagnostic output is not the replay journal |
| [Read index](../operations/read-index.md) | A process-private, on-demand index of committed reads and schema facts in Engine, on by default, with Python counters and a switch | Not stored and not shared between processes; history calls are not served by it. Engine and Shared suites pass with it on under GCC, Clang, MSVC 19.44 and Apple Clang; the Python methods were exercised on macOS only |

## Recorded evidence

| Checkpoint | Evidence | Scope limit |
| --- | --- | --- |
| Engine `091ffe24`, Memory `1f6d7da0`, workspace `268ca689` | 13 GCI profiles, 24 configurations, 1,360 passing cases; zero failures/errors/skips | Committed-source snapshot `b5e310b9d812010c349d289ed70a9ecbe729143c32f72fb153467ca3e0d4d20c`; later Shared/provider work excluded |
| Archived Shared E | 13 profiles, 24 fresh XML reports, 1,104 passing cases; zero failures/errors/skips | Native frozen source; newer logging/dependency changes excluded |
| Shared E provider source | 88 fresh XML reports, 5,918 passing cases across Files/Catalog/Journal/Mapped | Exact provider inputs/projections audited; later source changes excluded |
| Native Core Py provider/generated classes | Owner-reported completion: 2,024 passed, 16 expected Windows fresh-creation skips, zero failures/errors, 30 Debug/Release configurations across 15 profile aliases | Eleven distinct OS/compiler/filesystem combinations; exact frozen captures below; later Windows creation changes excluded |
| Record-local schema migrations | 484 Reference/Core Py/Python passes, 1 skip. 13 installed Windows Shared passes. Full Raspberry Pi Release on external XFS passed 183 tests with 7 skips and no failures or errors. | [Locked alpha migration qualification](https://github.com/owebeeone/gyldan-wz/blob/eff2fb5a082eb6b837ad497dcc12492ab2d5afdb/dev-docs/IMPLEMENTATION_STATUS.md) |
| Runtime tree layouts and journal recovery | Installed Shared Python passed 189 tests on Windows with 8 skips and 190 on WSL ext4 with 7 skips. On both hosts, a live reader blocked incompatible-format recovery and replay succeeded after it closed. | `main` for alpha. macOS runtime qualification remains open. |
| New Windows directory-creation change | Separate local NTFS acceptance for Files, public C++ creation and installed Python generated-object persistence/reopen | Expanded GCI ongoing; ReFS/unqualified routes refuse; not part of the 2,024-pass baseline |
| Earlier Shared Python catalog/logging bridge | Seven GCI profiles, Debug and Release; 22 plugin tests per configuration | Historical source `807da8b772292000a7771029144428c67a2a52cc8727ecabc5fef598f3bba1fd`; precedes Core Py adapter |
| Earlier native model/CLI expansion | Installed Debug wheels: WSL 26 passed; Windows 25 passed plus one creation-capability skip; MSVC Release build | Historical scripting-only checkpoint, superseded by the provider baseline for generated-object capability |

The provider's non-Pi capture is:

```text
8d74f9599b25b788934eee0102cb312771428b5efefbe6cf5181ad686dfb1992
```

The final Pi capture is:

```text
fda49587258b671808ec8edb671138e4161b49ad5d0985e7b6540d5dacd99e83
```

Runtime and test sources are byte-identical between these captures; differences
are timeout configurability and README/validation text. The 15 aliases include
paired Windows names that each executed their own runs. They represent 11
distinct OS/compiler/filesystem combinations, not 15 distinct hardware platforms.
Each installed report contains 68 cases. Non-Pi contributes 1,616 passes and
16 skips across 24 configurations; Pi contributes 408 passes across six.

These suites build and install the Core Py, object-layer and native-provider
wheels together. They cover reusable model/query/single-parent history contracts,
YIDL-generated classes and folders, metadata/cached readings, pending snapshots,
rollback, separate-process persistence, integer boundaries, explicit-close
lifetime and the generated-object example. No memory-provider fallback is used.

Shared E's Pi primary builds ran on XFS. Verified identical artifacts then ran
complete, unfiltered CTest on ext4 and Btrfs fixtures, with fresh output for each
configuration. Those are filesystem runtime qualifications, not independent
primary compilations on every filesystem.

The x86-64 Mac profiles execute through Rosetta on Apple Silicon. They do not
qualify native Intel hardware. GCI used actual configured compilers and selected
extension interpreters; controller Python can differ from extension Python.
The native provider's Windows 10 baseline uses CPython **3.14.0rc3**, not a final
3.14.0 interpreter. Its historical `win-x86` labels select x64, not 32-bit Windows.
Mac/Pi workers inherited an 8,192-descriptor budget; that is not an automatic
application resource-limit change.

## Current limits

- Windows fresh creation is skipped by the completed provider baseline. A newer
  local NTFS change has separate local acceptance and ongoing GCI; ReFS and
  unqualified routes still refuse strict recursive creation.
- Multi-parent native handle inheritance is explicitly unsupported and tested
  as a named refusal. The provider baseline covers the single-parent contract.
- Typed native journal error classification is preserved, but the baseline does
  not inject an actual UnitFiles append failure or qualify physical power cuts.
- Long live histories can require a higher process descriptor budget. Explicit
  close releases native resources without garbage collection; the library does
  not raise application limits automatically.
- The earlier provider matrix predates the Python migration API. The recorded
  CLI still has no destructive restore command.
- Physical query indexes, reclamation and other explicitly deferred features
  are separate from the working first-build model semantics.
- Functional native recovery tests do not establish power-cut survival for
  every device/controller. No general one-command native backup/restore workflow
  is claimed by the current CLI.
- Subinterpreter and free-threaded Python qualification is not claimed.

The owning repositories' validation reports retain exact hashes, reports,
compilers, actual test output and capability limits. This site's source
provenance identifies which owner records were imported. When evidence changes,
update the corresponding row rather than replacing a failure with an inferred
pass.

See [platform capabilities](../operations/platforms.md),
[compatibility](compatibility.md), and [recovery boundaries](../operations/recovery-and-backups.md).
