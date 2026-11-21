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
| gyldan-store | [`f827b383305f`](https://github.com/owebeeone/gyldan-store/tree/f827b383305f04e6529f4a8e9088de914c490cf9) | 9 |
| gyldan-radix-map | [`afe024fa66f9`](https://github.com/owebeeone/gyldan-radix-map/tree/afe024fa66f92f5e06fe876ad23eceeb4ea6327e) | 8 |
| gyldan-object-table | [`7943d11f25d7`](https://github.com/owebeeone/gyldan-object-table/tree/7943d11f25d7c68e280b5aa48c6aefe01e10963b) | 9 |
| gyldan-bplus-tree | [`381652308fa5`](https://github.com/owebeeone/gyldan-bplus-tree/tree/381652308fa549c92955aae65be87dc536ed57e7) | 9 |
| gyldan-grow-list | [`f9895f7a8b69`](https://github.com/owebeeone/gyldan-grow-list/tree/f9895f7a8b693210ac92549d468fac4e49bbb50c) | 9 |
| gyldan-generations | [`bf5202140a4b`](https://github.com/owebeeone/gyldan-generations/tree/bf5202140a4bc21572fc8165150871c64810204b) | 11 |
| gyldan-files | [`f0a23423e9cb`](https://github.com/owebeeone/gyldan-files/tree/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74) | 10 |
| gyldan-catalog | [`04816e630195`](https://github.com/owebeeone/gyldan-catalog/tree/04816e6301950a99e658d45168c12d7d50e781e1) | 10 |
| gyldan-journal | [`a448acb4ef58`](https://github.com/owebeeone/gyldan-journal/tree/a448acb4ef589ab84107519b6c6dd6729bf4f934) | 11 |
| gyldan-mapped | [`ae3bbfe1e35b`](https://github.com/owebeeone/gyldan-mapped/tree/ae3bbfe1e35b0b9daea40e3f08b34934a4dd56f2) | 11 |
| gyldan-core | [`b58360fb5470`](https://github.com/owebeeone/gyldan-core/tree/b58360fb547051f63a7cb77bc80818b2dee36297) | 19 |
| gyldan-engine | [`a305cf380c4b`](https://github.com/owebeeone/gyldan-engine/tree/a305cf380c4bf83db00a8fc0b2f5b04252bd6122) | 12 |
| gyldan-memory | [`c21a75fe896a`](https://github.com/owebeeone/gyldan-memory/tree/c21a75fe896abd0c72fe355bf6f0f23a565d5f7b) | 7 |
| gyldan-shared | [`6c513edc99f8`](https://github.com/owebeeone/gyldan-shared/tree/6c513edc99f86f02159a7afd0322435fc800d5aa) | 11 |
| gyldan-log | [`2029b923b364`](https://github.com/owebeeone/gyldan-log/tree/2029b923b3643fc619d207011a98edf04e2bdb0d) | 8 |
| gyldan-testing | [`8269484e23f6`](https://github.com/owebeeone/gyldan-testing/tree/8269484e23f6838888372458a946cfa363d006d0) | 8 |
| gyldan-shared-py | [`cdb2c7a54dd6`](https://github.com/owebeeone/gyldan-shared-py/tree/cdb2c7a54dd6b5a3df042bebc04f3d99c5aeaf7a) | 25 |
| gyldan-core-py | [`e4a9c6ee9d6d`](https://github.com/owebeeone/gyldan-core-py/tree/e4a9c6ee9d6d520efd9bbf1fd59e4b42b5fccbec) | 18 |
| gyldan-python | [`fff5637ae41d`](https://github.com/owebeeone/gyldan-python/tree/fff5637ae41d1a43f64ffd57c247e41bfbc0fb83) | 19 |
| gyldan-test-py | [`1db7bef51676`](https://github.com/owebeeone/gyldan-test-py/tree/1db7bef5167626693518f6d96876b7015fa2d5fd) | 7 |
| gyldan-gci | [`191cb26824c7`](https://github.com/owebeeone/gyldan-gci/tree/191cb26824c76b5cfebdeb2c218812e76da09836) | 5 |
| gyldan-wz | [`b1de0a5a68d8`](https://github.com/owebeeone/gyldan-wz/tree/b1de0a5a68d831267c446064b3eb735a6a3d8e37) | 4 |

## Owner validation records

- [gyldan-bplus-tree: VALIDATION.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/381652308fa549c92955aae65be87dc536ed57e7/dev-docs/VALIDATION.md)
- [gyldan-catalog: VALIDATION.md](https://github.com/owebeeone/gyldan-catalog/blob/04816e6301950a99e658d45168c12d7d50e781e1/dev-docs/VALIDATION.md)
- [gyldan-core: VALIDATION.md](https://github.com/owebeeone/gyldan-core/blob/b58360fb547051f63a7cb77bc80818b2dee36297/dev-docs/VALIDATION.md)
- [gyldan-engine: TESTING_CHECKPOINT.md](https://github.com/owebeeone/gyldan-engine/blob/a305cf380c4bf83db00a8fc0b2f5b04252bd6122/dev-docs/TESTING_CHECKPOINT.md)
- [gyldan-engine: VALIDATION.md](https://github.com/owebeeone/gyldan-engine/blob/a305cf380c4bf83db00a8fc0b2f5b04252bd6122/dev-docs/VALIDATION.md)
- [gyldan-files: VALIDATION.md](https://github.com/owebeeone/gyldan-files/blob/f0a23423e9cb8da38e69aa5cd336bbc2fc626a74/dev-docs/VALIDATION.md)
- [gyldan-gci: VALIDATION.md](https://github.com/owebeeone/gyldan-gci/blob/191cb26824c76b5cfebdeb2c218812e76da09836/dev-docs/VALIDATION.md)
- [gyldan-generations: VALIDATION.md](https://github.com/owebeeone/gyldan-generations/blob/bf5202140a4bc21572fc8165150871c64810204b/dev-docs/VALIDATION.md)
- [gyldan-grow-list: VALIDATION.md](https://github.com/owebeeone/gyldan-grow-list/blob/f9895f7a8b693210ac92549d468fac4e49bbb50c/dev-docs/VALIDATION.md)
- [gyldan-journal: VALIDATION.md](https://github.com/owebeeone/gyldan-journal/blob/a448acb4ef589ab84107519b6c6dd6729bf4f934/dev-docs/VALIDATION.md)
- [gyldan-key-encoding: VALIDATION.md](https://github.com/owebeeone/gyldan-key-encoding/blob/cd646cc2c128a7c7579f9d84aa8ecf483dc9b851/dev-docs/VALIDATION.md)
- [gyldan-log: VALIDATION.md](https://github.com/owebeeone/gyldan-log/blob/2029b923b3643fc619d207011a98edf04e2bdb0d/dev-docs/VALIDATION.md)
- [gyldan-mapped: VALIDATION.md](https://github.com/owebeeone/gyldan-mapped/blob/ae3bbfe1e35b0b9daea40e3f08b34934a4dd56f2/dev-docs/VALIDATION.md)
- [gyldan-memory: VALIDATION.md](https://github.com/owebeeone/gyldan-memory/blob/c21a75fe896abd0c72fe355bf6f0f23a565d5f7b/dev-docs/VALIDATION.md)
- [gyldan-object-table: VALIDATION.md](https://github.com/owebeeone/gyldan-object-table/blob/7943d11f25d7c68e280b5aa48c6aefe01e10963b/dev-docs/VALIDATION.md)
- [gyldan-python: STAGING_ROLLBACK_VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/fff5637ae41d1a43f64ffd57c247e41bfbc0fb83/dev-docs/STAGING_ROLLBACK_VALIDATION.md)
- [gyldan-python: VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/fff5637ae41d1a43f64ffd57c247e41bfbc0fb83/dev-docs/VALIDATION.md)
- [gyldan-query: VALIDATION.md](https://github.com/owebeeone/gyldan-query/blob/88161fc32c60a0a944f27cbdde1fef0d5344a919/dev-docs/VALIDATION.md)
- [gyldan-radix-map: VALIDATION.md](https://github.com/owebeeone/gyldan-radix-map/blob/afe024fa66f92f5e06fe876ad23eceeb4ea6327e/dev-docs/VALIDATION.md)
- [gyldan-shared: Validation.md](https://github.com/owebeeone/gyldan-shared/blob/6c513edc99f86f02159a7afd0322435fc800d5aa/dev-docs/Validation.md)
- [gyldan-shared-py: VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/cdb2c7a54dd6b5a3df042bebc04f3d99c5aeaf7a/dev-docs/VALIDATION.md)
- [gyldan-shared-py: WINDOWS_CREATION_VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/cdb2c7a54dd6b5a3df042bebc04f3d99c5aeaf7a/dev-docs/WINDOWS_CREATION_VALIDATION.md)
- [gyldan-store: VALIDATION.md](https://github.com/owebeeone/gyldan-store/blob/f827b383305f04e6529f4a8e9088de914c490cf9/dev-docs/VALIDATION.md)
- [gyldan-test-py: VALIDATION.md](https://github.com/owebeeone/gyldan-test-py/blob/1db7bef5167626693518f6d96876b7015fa2d5fd/dev-docs/VALIDATION.md)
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
