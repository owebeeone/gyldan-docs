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
| gyldan-base | [`53c9dcec981e`](https://github.com/owebeeone/gyldan-base/tree/53c9dcec981e170aa08dbd3b53dd3b5beb290949) | 8 |
| gyldan-bigint | [`24aa96ee1f7c`](https://github.com/owebeeone/gyldan-bigint/tree/24aa96ee1f7c7046dbdef35d377d179f554b3dc0) | 6 |
| gyldan-key-encoding | [`cd646cc2c128`](https://github.com/owebeeone/gyldan-key-encoding/tree/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851) | 9 |
| gyldan-query | [`88161fc32c60`](https://github.com/owebeeone/gyldan-query/tree/88161fc32c60a0a944f27cbdde1fef0d5344a919) | 9 |
| gyldan-store | [`45d14a610daf`](https://github.com/owebeeone/gyldan-store/tree/45d14a610dafcb2480515f02e972f84be58a94b6) | 9 |
| gyldan-radix-map | [`20e5c2f3018f`](https://github.com/owebeeone/gyldan-radix-map/tree/20e5c2f3018ff41c6edf0ec8b463333126ffcdce) | 8 |
| gyldan-object-table | [`f4e8dfb73dbe`](https://github.com/owebeeone/gyldan-object-table/tree/f4e8dfb73dbe624a2651cdbc036bbd765751e9c2) | 9 |
| gyldan-bplus-tree | [`26985a9f43c3`](https://github.com/owebeeone/gyldan-bplus-tree/tree/26985a9f43c3328cca7839af0489c274da923e63) | 9 |
| gyldan-grow-list | [`f9895f7a8b69`](https://github.com/owebeeone/gyldan-grow-list/tree/f9895f7a8b693210ac92549d468fac4e49bbb50c) | 9 |
| gyldan-generations | [`22d76c95ecee`](https://github.com/owebeeone/gyldan-generations/tree/22d76c95ecee5357534fccdf6fe5b88d6508061e) | 11 |
| gyldan-files | [`f0a23423e9cb`](https://github.com/owebeeone/gyldan-files/tree/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74) | 10 |
| gyldan-catalog | [`04816e630195`](https://github.com/owebeeone/gyldan-catalog/tree/04816e6301950a99e658d45168c12d7d50e781e1) | 10 |
| gyldan-journal | [`a448acb4ef58`](https://github.com/owebeeone/gyldan-journal/tree/a448acb4ef589ab84107519b6c6dd6729bf4f934) | 11 |
| gyldan-mapped | [`fd40089a8021`](https://github.com/owebeeone/gyldan-mapped/tree/fd40089a8021dfe70cb1ae769702441c6da37a6b) | 11 |
| gyldan-core | [`0e13d2fcdb8f`](https://github.com/owebeeone/gyldan-core/tree/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c) | 19 |
| gyldan-engine | [`ae256770567e`](https://github.com/owebeeone/gyldan-engine/tree/ae256770567efad317964aee2c69011eadf9ebd2) | 12 |
| gyldan-memory | [`13085fcf308d`](https://github.com/owebeeone/gyldan-memory/tree/13085fcf308dfc1a213bddfdc36d5f7582015865) | 7 |
| gyldan-shared | [`83a2862e03fc`](https://github.com/owebeeone/gyldan-shared/tree/83a2862e03fc913336276968fc8fe9f61f1f6477) | 11 |
| gyldan-log | [`2029b923b364`](https://github.com/owebeeone/gyldan-log/tree/2029b923b3643fc619d207011a98edf04e2bdb0d) | 8 |
| gyldan-testing | [`8269484e23f6`](https://github.com/owebeeone/gyldan-testing/tree/8269484e23f6838888372458a946cfa363d006d0) | 8 |
| gyldan-shared-py | [`2956e583d3c5`](https://github.com/owebeeone/gyldan-shared-py/tree/2956e583d3c537599f2f6191cd8819b552187da4) | 28 |
| gyldan-core-py | [`e74f51ef7054`](https://github.com/owebeeone/gyldan-core-py/tree/e74f51ef70544af82f2adde4466e82d8d30f7254) | 21 |
| gyldan-python | [`c4d4b7011d6d`](https://github.com/owebeeone/gyldan-python/tree/c4d4b7011d6da69b94c0d7a1ae7f1273ca25d8b4) | 20 |
| gyldan-test-py | [`5f904e3b7d36`](https://github.com/owebeeone/gyldan-test-py/tree/5f904e3b7d36f3cafd2086dd579a796b813290b7) | 7 |
| gyldan-gci | [`191cb26824c7`](https://github.com/owebeeone/gyldan-gci/tree/191cb26824c76b5cfebdeb2c218812e76da09836) | 5 |
| gyldan-wz | [`e1a0f5ab8ff0`](https://github.com/owebeeone/gyldan-wz/tree/e1a0f5ab8ff08012696831ffedf642231c42ad4a) | 4 |

## Owner validation records

- [gyldan-bplus-tree: VALIDATION.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/26985a9f43c3328cca7839af0489c274da923e63/dev-docs/VALIDATION.md)
- [gyldan-catalog: VALIDATION.md](https://github.com/owebeeone/gyldan-catalog/blob/04816e6301950a99e658d45168c12d7d50e781e1/dev-docs/VALIDATION.md)
- [gyldan-core: VALIDATION.md](https://github.com/owebeeone/gyldan-core/blob/0e13d2fcdb8fc156f8be36fa290d1e470c9c933c/dev-docs/VALIDATION.md)
- [gyldan-engine: TESTING_CHECKPOINT.md](https://github.com/owebeeone/gyldan-engine/blob/ae256770567efad317964aee2c69011eadf9ebd2/dev-docs/TESTING_CHECKPOINT.md)
- [gyldan-engine: VALIDATION.md](https://github.com/owebeeone/gyldan-engine/blob/ae256770567efad317964aee2c69011eadf9ebd2/dev-docs/VALIDATION.md)
- [gyldan-files: VALIDATION.md](https://github.com/owebeeone/gyldan-files/blob/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74/dev-docs/VALIDATION.md)
- [gyldan-gci: VALIDATION.md](https://github.com/owebeeone/gyldan-gci/blob/191cb26824c76b5cfebdeb2c218812e76da09836/dev-docs/VALIDATION.md)
- [gyldan-generations: VALIDATION.md](https://github.com/owebeeone/gyldan-generations/blob/22d76c95ecee5357534fccdf6fe5b88d6508061e/dev-docs/VALIDATION.md)
- [gyldan-grow-list: VALIDATION.md](https://github.com/owebeeone/gyldan-grow-list/blob/f9895f7a8b693210ac92549d468fac4e49bbb50c/dev-docs/VALIDATION.md)
- [gyldan-journal: VALIDATION.md](https://github.com/owebeeone/gyldan-journal/blob/a448acb4ef589ab84107519b6c6dd6729bf4f934/dev-docs/VALIDATION.md)
- [gyldan-key-encoding: VALIDATION.md](https://github.com/owebeeone/gyldan-key-encoding/blob/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851/dev-docs/VALIDATION.md)
- [gyldan-log: VALIDATION.md](https://github.com/owebeeone/gyldan-log/blob/2029b923b3643fc619d207011a98edf04e2bdb0d/dev-docs/VALIDATION.md)
- [gyldan-mapped: VALIDATION.md](https://github.com/owebeeone/gyldan-mapped/blob/fd40089a8021dfe70cb1ae769702441c6da37a6b/dev-docs/VALIDATION.md)
- [gyldan-memory: VALIDATION.md](https://github.com/owebeeone/gyldan-memory/blob/13085fcf308dfc1a213bddfdc36d5f7582015865/dev-docs/VALIDATION.md)
- [gyldan-object-table: VALIDATION.md](https://github.com/owebeeone/gyldan-object-table/blob/f4e8dfb73dbe624a2651cdbc036bbd765751e9c2/dev-docs/VALIDATION.md)
- [gyldan-python: STAGING_ROLLBACK_VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/c4d4b7011d6da69b94c0d7a1ae7f1273ca25d8b4/dev-docs/STAGING_ROLLBACK_VALIDATION.md)
- [gyldan-python: VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/c4d4b7011d6da69b94c0d7a1ae7f1273ca25d8b4/dev-docs/VALIDATION.md)
- [gyldan-query: VALIDATION.md](https://github.com/owebeeone/gyldan-query/blob/88161fc32c60a0a944f27cbdde1fef0d5344a919/dev-docs/VALIDATION.md)
- [gyldan-radix-map: VALIDATION.md](https://github.com/owebeeone/gyldan-radix-map/blob/20e5c2f3018ff41c6edf0ec8b463333126ffcdce/dev-docs/VALIDATION.md)
- [gyldan-shared: Validation.md](https://github.com/owebeeone/gyldan-shared/blob/83a2862e03fc913336276968fc8fe9f61f1f6477/dev-docs/Validation.md)
- [gyldan-shared-py: VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/2956e583d3c537599f2f6191cd8819b552187da4/dev-docs/VALIDATION.md)
- [gyldan-shared-py: WINDOWS_CREATION_VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/2956e583d3c537599f2f6191cd8819b552187da4/dev-docs/WINDOWS_CREATION_VALIDATION.md)
- [gyldan-store: VALIDATION.md](https://github.com/owebeeone/gyldan-store/blob/45d14a610dafcb2480515f02e972f84be58a94b6/dev-docs/VALIDATION.md)
- [gyldan-test-py: VALIDATION.md](https://github.com/owebeeone/gyldan-test-py/blob/5f904e3b7d36f3cafd2086dd579a796b813290b7/dev-docs/VALIDATION.md)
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
