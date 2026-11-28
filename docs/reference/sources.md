# Source revisions and evidence

The site bundles selected committed owner documentation and API source under
`vendor/`, with full commit IDs and SHA-256 digests in `source-manifest.json`.
Those selected inputs make documentation builds independent of access to other
private repositories. They are reference inputs, not a complete buildable source
distribution. Authoritative source links may require GitHub repository access.

Updates are explicit: `python tools/sync_sources.py --workspace ..`, followed by
`python tools/generate_reference.py`. Verification uses `--check` on each tool
and needs only this repository. It does not fetch or import native code. Review
the changed revisions, generated contracts and examples together.

| Repository | Commit | Bundled files |
| --- | --- | ---: |
| gyldan-base | [`853dc4d8866c`](https://github.com/owebeeone/gyldan-base/tree/853dc4d8866c7492646d7579c57c7adb612c845a) | 9 |
| gyldan-bigint | [`24aa96ee1f7c`](https://github.com/owebeeone/gyldan-bigint/tree/24aa96ee1f7c7046dbdef35d377d179f554b3dc0) | 6 |
| gyldan-key-encoding | [`cd646cc2c128`](https://github.com/owebeeone/gyldan-key-encoding/tree/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851) | 9 |
| gyldan-query | [`f11ebf111207`](https://github.com/owebeeone/gyldan-query/tree/f11ebf1112077221d76ea7b4ce0bfa2e029b08be) | 9 |
| gyldan-store | [`8feaba2c21ff`](https://github.com/owebeeone/gyldan-store/tree/8feaba2c21ff45c1cc0172b23dd47711f1226af0) | 9 |
| gyldan-radix-map | [`5c0fd3a69e4d`](https://github.com/owebeeone/gyldan-radix-map/tree/5c0fd3a69e4de4c8cf36de55ed3705ec4a34e097) | 9 |
| gyldan-object-table | [`bfb89f245ac0`](https://github.com/owebeeone/gyldan-object-table/tree/bfb89f245ac0618accea197162589bc68c79ade9) | 9 |
| gyldan-bplus-tree | [`da933eeab6c3`](https://github.com/owebeeone/gyldan-bplus-tree/tree/da933eeab6c3ec2175bff7b30b3059547a54ad29) | 10 |
| gyldan-grow-list | [`4191430ed8ed`](https://github.com/owebeeone/gyldan-grow-list/tree/4191430ed8ed3f115ebb7393810e1f362752ef8a) | 9 |
| gyldan-generations | [`22d76c95ecee`](https://github.com/owebeeone/gyldan-generations/tree/22d76c95ecee5357534fccdf6fe5b88d6508061e) | 11 |
| gyldan-files | [`5736befbeffb`](https://github.com/owebeeone/gyldan-files/tree/5736befbeffb6d99c47ecdc60205418ca596d2d2) | 10 |
| gyldan-catalog | [`006c256a1277`](https://github.com/owebeeone/gyldan-catalog/tree/006c256a12771c791600989a469281354ffaaaf0) | 10 |
| gyldan-journal | [`0246714c7103`](https://github.com/owebeeone/gyldan-journal/tree/0246714c7103c3e3aaf59915e49e802a935f2af2) | 11 |
| gyldan-mapped | [`f253a42d4670`](https://github.com/owebeeone/gyldan-mapped/tree/f253a42d4670614e0e962bc5f70ce868e30f917b) | 12 |
| gyldan-core | [`a1ca59422f57`](https://github.com/owebeeone/gyldan-core/tree/a1ca59422f574e72182125ec5956d0b02300c73f) | 19 |
| gyldan-engine | [`b25756cb5d99`](https://github.com/owebeeone/gyldan-engine/tree/b25756cb5d991eaa3f3a186bf40036721caa4b0c) | 12 |
| gyldan-memory | [`13085fcf308d`](https://github.com/owebeeone/gyldan-memory/tree/13085fcf308dfc1a213bddfdc36d5f7582015865) | 7 |
| gyldan-shared | [`ebbf4d2cca08`](https://github.com/owebeeone/gyldan-shared/tree/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8) | 12 |
| gyldan-log | [`2029b923b364`](https://github.com/owebeeone/gyldan-log/tree/2029b923b3643fc619d207011a98edf04e2bdb0d) | 8 |
| gyldan-testing | [`8269484e23f6`](https://github.com/owebeeone/gyldan-testing/tree/8269484e23f6838888372458a946cfa363d006d0) | 8 |
| gyldan-shared-py | [`2deb4d45ae37`](https://github.com/owebeeone/gyldan-shared-py/tree/2deb4d45ae37e25ebf51e9423289bf5f6229a459) | 28 |
| gyldan-core-py | [`bc03c77231ca`](https://github.com/owebeeone/gyldan-core-py/tree/bc03c77231ca368cda3b578b145dde1c6a780442) | 21 |
| gyldan-python | [`609ff8a30164`](https://github.com/owebeeone/gyldan-python/tree/609ff8a301642686d25c3f10b2866188b4fc8722) | 20 |
| gyldan-test-py | [`eb691d593884`](https://github.com/owebeeone/gyldan-test-py/tree/eb691d5938843965350df64994440ba9e6131726) | 7 |
| gyldan-gci | [`191cb26824c7`](https://github.com/owebeeone/gyldan-gci/tree/191cb26824c76b5cfebdeb2c218812e76da09836) | 5 |
| gyldan-wz | [`5e9b4b3d4e7b`](https://github.com/owebeeone/gyldan-wz/tree/5e9b4b3d4e7b0c681ccf98d17432f248db75da85) | 4 |

## Owner validation records

- [gyldan-bplus-tree: VALIDATION.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/da933eeab6c3ec2175bff7b30b3059547a54ad29/dev-docs/VALIDATION.md)
- [gyldan-catalog: VALIDATION.md](https://github.com/owebeeone/gyldan-catalog/blob/006c256a12771c791600989a469281354ffaaaf0/dev-docs/VALIDATION.md)
- [gyldan-core: VALIDATION.md](https://github.com/owebeeone/gyldan-core/blob/a1ca59422f574e72182125ec5956d0b02300c73f/dev-docs/VALIDATION.md)
- [gyldan-engine: TESTING_CHECKPOINT.md](https://github.com/owebeeone/gyldan-engine/blob/b25756cb5d991eaa3f3a186bf40036721caa4b0c/dev-docs/TESTING_CHECKPOINT.md)
- [gyldan-engine: VALIDATION.md](https://github.com/owebeeone/gyldan-engine/blob/b25756cb5d991eaa3f3a186bf40036721caa4b0c/dev-docs/VALIDATION.md)
- [gyldan-files: VALIDATION.md](https://github.com/owebeeone/gyldan-files/blob/5736befbeffb6d99c47ecdc60205418ca596d2d2/dev-docs/VALIDATION.md)
- [gyldan-gci: VALIDATION.md](https://github.com/owebeeone/gyldan-gci/blob/191cb26824c76b5cfebdeb2c218812e76da09836/dev-docs/VALIDATION.md)
- [gyldan-generations: VALIDATION.md](https://github.com/owebeeone/gyldan-generations/blob/22d76c95ecee5357534fccdf6fe5b88d6508061e/dev-docs/VALIDATION.md)
- [gyldan-grow-list: VALIDATION.md](https://github.com/owebeeone/gyldan-grow-list/blob/4191430ed8ed3f115ebb7393810e1f362752ef8a/dev-docs/VALIDATION.md)
- [gyldan-journal: VALIDATION.md](https://github.com/owebeeone/gyldan-journal/blob/0246714c7103c3e3aaf59915e49e802a935f2af2/dev-docs/VALIDATION.md)
- [gyldan-key-encoding: VALIDATION.md](https://github.com/owebeeone/gyldan-key-encoding/blob/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851/dev-docs/VALIDATION.md)
- [gyldan-log: VALIDATION.md](https://github.com/owebeeone/gyldan-log/blob/2029b923b3643fc619d207011a98edf04e2bdb0d/dev-docs/VALIDATION.md)
- [gyldan-mapped: VALIDATION.md](https://github.com/owebeeone/gyldan-mapped/blob/f253a42d4670614e0e962bc5f70ce868e30f917b/dev-docs/VALIDATION.md)
- [gyldan-memory: VALIDATION.md](https://github.com/owebeeone/gyldan-memory/blob/13085fcf308dfc1a213bddfdc36d5f7582015865/dev-docs/VALIDATION.md)
- [gyldan-object-table: VALIDATION.md](https://github.com/owebeeone/gyldan-object-table/blob/bfb89f245ac0618accea197162589bc68c79ade9/dev-docs/VALIDATION.md)
- [gyldan-python: STAGING_ROLLBACK_VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/609ff8a301642686d25c3f10b2866188b4fc8722/dev-docs/STAGING_ROLLBACK_VALIDATION.md)
- [gyldan-python: VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/609ff8a301642686d25c3f10b2866188b4fc8722/dev-docs/VALIDATION.md)
- [gyldan-query: VALIDATION.md](https://github.com/owebeeone/gyldan-query/blob/f11ebf1112077221d76ea7b4ce0bfa2e029b08be/dev-docs/VALIDATION.md)
- [gyldan-radix-map: VALIDATION.md](https://github.com/owebeeone/gyldan-radix-map/blob/5c0fd3a69e4de4c8cf36de55ed3705ec4a34e097/dev-docs/VALIDATION.md)
- [gyldan-shared: Validation.md](https://github.com/owebeeone/gyldan-shared/blob/ebbf4d2cca08f5e2fe76cf3cf28ba22deae0e3e8/dev-docs/Validation.md)
- [gyldan-shared-py: VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/2deb4d45ae37e25ebf51e9423289bf5f6229a459/dev-docs/VALIDATION.md)
- [gyldan-shared-py: WINDOWS_CREATION_VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/2deb4d45ae37e25ebf51e9423289bf5f6229a459/dev-docs/WINDOWS_CREATION_VALIDATION.md)
- [gyldan-store: VALIDATION.md](https://github.com/owebeeone/gyldan-store/blob/8feaba2c21ff45c1cc0172b23dd47711f1226af0/dev-docs/VALIDATION.md)
- [gyldan-test-py: VALIDATION.md](https://github.com/owebeeone/gyldan-test-py/blob/eb691d5938843965350df64994440ba9e6131726/dev-docs/VALIDATION.md)
- [gyldan-testing: VALIDATION.md](https://github.com/owebeeone/gyldan-testing/blob/8269484e23f6838888372458a946cfa363d006d0/dev-docs/VALIDATION.md)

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

Frozen non-Pi capture:

`8d74f9599b25b788934eee0102cb312771428b5efefbe6cf5181ad686dfb1992`

Final Pi capture:

`fda49587258b671808ec8edb671138e4161b49ad5d0985e7b6540d5dacd99e83`

The two 870-file captures have byte-identical runtime/test source; differences
are CMake timeout configurability and README/validation documentation. Owner
comparison confirms the 12 `native/` and `src/` files at the pinned SharedPy
revision match the qualified baseline. The later Windows durable-directory fix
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

The map below is the committed workspace map at the recorded `gyldan-wz`
revision. It describes architecture/status as surveyed then; the validation
records above define the exact qualification boundaries.

![Gyldan repository map](repo-map.svg)
