# Source revisions and evidence

The site bundles selected committed owner documentation and API source under
`vendor/`. `source-manifest.json` records the provenance of every bundled file.
Those selected inputs make documentation builds independent of access to other
private repositories. They are reference inputs, not a complete buildable source
distribution. Authoritative source links may require GitHub repository access.

Updates are explicit: `python tools/sync_sources.py --workspace ..`, followed by
`python tools/generate_reference.py`. Verification uses `--check` on each tool
and needs only this repository. It does not fetch or import native code. Review
the changed revisions, generated contracts and examples together.

| Repository | Bundled files |
| --- | ---: |
| [gyldan-base](https://github.com/owebeeone/gyldan-base) | 9 |
| [gyldan-bigint](https://github.com/owebeeone/gyldan-bigint) | 6 |
| [gyldan-key-encoding](https://github.com/owebeeone/gyldan-key-encoding) | 9 |
| [gyldan-query](https://github.com/owebeeone/gyldan-query) | 9 |
| [gyldan-store](https://github.com/owebeeone/gyldan-store) | 9 |
| [gyldan-radix-map](https://github.com/owebeeone/gyldan-radix-map) | 9 |
| [gyldan-object-table](https://github.com/owebeeone/gyldan-object-table) | 9 |
| [gyldan-bplus-tree](https://github.com/owebeeone/gyldan-bplus-tree) | 10 |
| [gyldan-grow-list](https://github.com/owebeeone/gyldan-grow-list) | 9 |
| [gyldan-generations](https://github.com/owebeeone/gyldan-generations) | 11 |
| [gyldan-files](https://github.com/owebeeone/gyldan-files) | 10 |
| [gyldan-catalog](https://github.com/owebeeone/gyldan-catalog) | 10 |
| [gyldan-journal](https://github.com/owebeeone/gyldan-journal) | 11 |
| [gyldan-mapped](https://github.com/owebeeone/gyldan-mapped) | 12 |
| [gyldan-core](https://github.com/owebeeone/gyldan-core) | 19 |
| [gyldan-engine](https://github.com/owebeeone/gyldan-engine) | 12 |
| [gyldan-memory](https://github.com/owebeeone/gyldan-memory) | 7 |
| [gyldan-shared](https://github.com/owebeeone/gyldan-shared) | 12 |
| [gyldan-log](https://github.com/owebeeone/gyldan-log) | 8 |
| [gyldan-testing](https://github.com/owebeeone/gyldan-testing) | 8 |
| [gyldan-cowar](https://github.com/owebeeone/gyldan-cowar) | 5 |
| [gyldan-shared-py](https://github.com/owebeeone/gyldan-shared-py) | 28 |
| [gyldan-core-py](https://github.com/owebeeone/gyldan-core-py) | 21 |
| [gyldan-python](https://github.com/owebeeone/gyldan-python) | 20 |
| [gyldan-test-py](https://github.com/owebeeone/gyldan-test-py) | 7 |
| [gyldan-gci](https://github.com/owebeeone/gyldan-gci) | 5 |
| [gyldan-wz](https://github.com/owebeeone/gyldan-wz) | 4 |

## Owner validation records

- [gyldan-bplus-tree: VALIDATION.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/main/dev-docs/VALIDATION.md)
- [gyldan-catalog: VALIDATION.md](https://github.com/owebeeone/gyldan-catalog/blob/main/dev-docs/VALIDATION.md)
- [gyldan-core: VALIDATION.md](https://github.com/owebeeone/gyldan-core/blob/main/dev-docs/VALIDATION.md)
- [gyldan-cowar: VALIDATION.md](https://github.com/owebeeone/gyldan-cowar/blob/main/dev-docs/VALIDATION.md)
- [gyldan-engine: TESTING_CHECKPOINT.md](https://github.com/owebeeone/gyldan-engine/blob/main/dev-docs/TESTING_CHECKPOINT.md)
- [gyldan-engine: VALIDATION.md](https://github.com/owebeeone/gyldan-engine/blob/main/dev-docs/VALIDATION.md)
- [gyldan-files: VALIDATION.md](https://github.com/owebeeone/gyldan-files/blob/main/dev-docs/VALIDATION.md)
- [gyldan-gci: VALIDATION.md](https://github.com/owebeeone/gyldan-gci/blob/main/dev-docs/VALIDATION.md)
- [gyldan-generations: VALIDATION.md](https://github.com/owebeeone/gyldan-generations/blob/main/dev-docs/VALIDATION.md)
- [gyldan-grow-list: VALIDATION.md](https://github.com/owebeeone/gyldan-grow-list/blob/main/dev-docs/VALIDATION.md)
- [gyldan-journal: VALIDATION.md](https://github.com/owebeeone/gyldan-journal/blob/main/dev-docs/VALIDATION.md)
- [gyldan-key-encoding: VALIDATION.md](https://github.com/owebeeone/gyldan-key-encoding/blob/main/dev-docs/VALIDATION.md)
- [gyldan-log: VALIDATION.md](https://github.com/owebeeone/gyldan-log/blob/main/dev-docs/VALIDATION.md)
- [gyldan-mapped: VALIDATION.md](https://github.com/owebeeone/gyldan-mapped/blob/main/dev-docs/VALIDATION.md)
- [gyldan-memory: VALIDATION.md](https://github.com/owebeeone/gyldan-memory/blob/main/dev-docs/VALIDATION.md)
- [gyldan-object-table: VALIDATION.md](https://github.com/owebeeone/gyldan-object-table/blob/main/dev-docs/VALIDATION.md)
- [gyldan-python: STAGING_ROLLBACK_VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/main/dev-docs/STAGING_ROLLBACK_VALIDATION.md)
- [gyldan-python: VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/main/dev-docs/VALIDATION.md)
- [gyldan-query: VALIDATION.md](https://github.com/owebeeone/gyldan-query/blob/main/dev-docs/VALIDATION.md)
- [gyldan-radix-map: VALIDATION.md](https://github.com/owebeeone/gyldan-radix-map/blob/main/dev-docs/VALIDATION.md)
- [gyldan-shared: Validation.md](https://github.com/owebeeone/gyldan-shared/blob/main/dev-docs/Validation.md)
- [gyldan-shared-py: VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/main/dev-docs/VALIDATION.md)
- [gyldan-shared-py: WINDOWS_CREATION_VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/main/dev-docs/WINDOWS_CREATION_VALIDATION.md)
- [gyldan-store: VALIDATION.md](https://github.com/owebeeone/gyldan-store/blob/main/dev-docs/VALIDATION.md)
- [gyldan-test-py: VALIDATION.md](https://github.com/owebeeone/gyldan-test-py/blob/main/dev-docs/VALIDATION.md)
- [gyldan-testing: VALIDATION.md](https://github.com/owebeeone/gyldan-testing/blob/main/dev-docs/VALIDATION.md)

## Qualification scope

An API snapshot is not a claim that every working-tree edit has passed every
test. Each owner record identifies its tested source and limits. Engine/Memory's
working checkpoint reports 1,360 cases in 24 configurations; Shared's archived E
checkpoint reports 1,104 cases, and its provider archives report 5,918. Those
figures do not automatically qualify later logging or Python model-bridge work.

## Native Core Py and generated-object baseline

The owner-reported final provider baseline passed **2,024 cases, with 16 expected
Windows fresh-creation skips and zero failures/errors**, across 15 profile aliases
and 30 Debug/Release configurations. The aliases cover **11 distinct**
OS/compiler/filesystem combinations; paired Windows aliases ran separately.
The package includes Core Py model/query/layer conformance, generated objects
and folders, cached readings, snapshots, selected history, reopen and CLI checks.

The frozen non-Pi and final Pi source captures (870 files each) have byte-identical runtime/test source; differences
are CMake timeout configurability and README/validation documentation. Owner
comparison confirms the 12 `native/` and `src/` files in the bundled Shared Py
source match the qualified baseline. The later Windows durable-directory fix
is outside these captures and needs separate qualification. Windows fresh
creation remains an expected skip in that baseline.

Mac/Pi workers inherited an 8,192-descriptor budget. Pi CTest used a 7,200-second
test timeout; these are validation-worker settings, not library changes to an
application's process limits. Explicit-close lifetime cases bound resource
counts by the initial count plus eight rather than claiming literal zero delta.
Windows 10 ran CPython 3.14.0rc3, explicitly a prerelease. Rosetta x86 Mac
execution is not native Intel-hardware evidence. Controlled faults and error
translation do not certify every physical power cut or a genuine UnitFiles
append-failure injection.

The bundled committed validation document predates the final completion
addendum. The totals above record the owner's 18 November 2026 completion
report. Uncommitted handoff and Windows creation notes were not silently copied
into the source bundle. A future explicit source refresh can include them once
their owner commits them.

## Repository map

The map below is the committed workspace map bundled from `gyldan-wz`. It describes architecture/status as surveyed then; the validation
records above define the exact qualification boundaries.

![Gyldan repository map](repo-map.svg)
