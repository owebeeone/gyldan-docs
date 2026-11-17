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
| gyldan-base | [`622af7d444e0`](https://github.com/owebeeone/gyldan-base/tree/622af7d444e01c0f281538c1e4dc56c53f5c9280) | 8 |
| gyldan-bigint | [`0ff61501fdd0`](https://github.com/owebeeone/gyldan-bigint/tree/0ff61501fdd02f714fdd5a4de4abf44ab34618b2) | 6 |
| gyldan-key-encoding | [`c47ececec62f`](https://github.com/owebeeone/gyldan-key-encoding/tree/c47ececec62fbc5f6020056ae26af4bffc3acd93) | 9 |
| gyldan-query | [`60dafe62ebe0`](https://github.com/owebeeone/gyldan-query/tree/60dafe62ebe041b05ac704d5ac7dd6c27fbb2465) | 9 |
| gyldan-store | [`43e37e36b8eb`](https://github.com/owebeeone/gyldan-store/tree/43e37e36b8ebcda85492bd354a813ba06765a1d5) | 9 |
| gyldan-radix-map | [`f72984b1296c`](https://github.com/owebeeone/gyldan-radix-map/tree/f72984b1296c816c3c36b287f2cc3eebd0f3e2d7) | 8 |
| gyldan-object-table | [`6f76af8c0072`](https://github.com/owebeeone/gyldan-object-table/tree/6f76af8c007204c37b6b5de5e3d2a61c86962b95) | 9 |
| gyldan-bplus-tree | [`b81a16187df3`](https://github.com/owebeeone/gyldan-bplus-tree/tree/b81a16187df300f70adba66336e882cfdb4f4491) | 9 |
| gyldan-grow-list | [`e8d5d751ec74`](https://github.com/owebeeone/gyldan-grow-list/tree/e8d5d751ec74ae214f3932f7d0bc1b8bb1a2afaf) | 9 |
| gyldan-generations | [`569238cd0e43`](https://github.com/owebeeone/gyldan-generations/tree/569238cd0e433540a40a62e20d5652e87d3f8553) | 11 |
| gyldan-files | [`d31def7db4a7`](https://github.com/owebeeone/gyldan-files/tree/d31def7db4a7ba22580b56cd12f4050dfcee73d0) | 10 |
| gyldan-catalog | [`33428dbf5a78`](https://github.com/owebeeone/gyldan-catalog/tree/33428dbf5a78b623247a2263c821317a3eb12d93) | 10 |
| gyldan-journal | [`b5f749b799d4`](https://github.com/owebeeone/gyldan-journal/tree/b5f749b799d4f9f1e759308bc151bb88dc659640) | 11 |
| gyldan-mapped | [`bacec82cf72e`](https://github.com/owebeeone/gyldan-mapped/tree/bacec82cf72eb2e3b1d8732bf5fb5b08d7f8cbca) | 11 |
| gyldan-core | [`bb2dbf802a3a`](https://github.com/owebeeone/gyldan-core/tree/bb2dbf802a3a6512bd3c032efd9ba71c5af2a8fc) | 19 |
| gyldan-engine | [`bf0f990334cd`](https://github.com/owebeeone/gyldan-engine/tree/bf0f990334cdb63ff98e9db141e0a5f70160ea7f) | 12 |
| gyldan-memory | [`d04b14f3ecc7`](https://github.com/owebeeone/gyldan-memory/tree/d04b14f3ecc7095b60d5e3f03f3fbd1ccd1e2919) | 7 |
| gyldan-shared | [`25eae3e9af5d`](https://github.com/owebeeone/gyldan-shared/tree/25eae3e9af5ddd86cac0532367a03de5e553534e) | 11 |
| gyldan-log | [`1374a68f451a`](https://github.com/owebeeone/gyldan-log/tree/1374a68f451a835cd024daa7e184bf6377bc8664) | 8 |
| gyldan-testing | [`19f8213feb60`](https://github.com/owebeeone/gyldan-testing/tree/19f8213feb6093f35c292f2f10ac29cf15ed3174) | 8 |
| gyldan-shared-py | [`69b7cf7b7556`](https://github.com/owebeeone/gyldan-shared-py/tree/69b7cf7b7556ca087841661d98fd0c2e09556484) | 23 |
| gyldan-core-py | [`77647844ef92`](https://github.com/owebeeone/gyldan-core-py/tree/77647844ef923bd1fca20f6052f9ab0f745b6f0e) | 16 |
| gyldan-python | [`5fb9aa47b7e6`](https://github.com/owebeeone/gyldan-python/tree/5fb9aa47b7e62d9e8bc88ad55d2c38ab4415e296) | 17 |
| gyldan-test-py | [`5181e286ea60`](https://github.com/owebeeone/gyldan-test-py/tree/5181e286ea60ddec534a67541315923c5304ec1f) | 7 |
| gyldan-gci | [`a994d5d8400a`](https://github.com/owebeeone/gyldan-gci/tree/a994d5d8400a59d175a3f0e0951c093949e06d88) | 5 |
| gyldan-wz | [`c13d1c7de2ee`](https://github.com/owebeeone/gyldan-wz/tree/c13d1c7de2eefee4ebd40e7ad7a3a6759130ef67) | 4 |

## Owner validation records

- [gyldan-bplus-tree: VALIDATION.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/b81a16187df300f70adba66336e882cfdb4f4491/dev-docs/VALIDATION.md)
- [gyldan-catalog: VALIDATION.md](https://github.com/owebeeone/gyldan-catalog/blob/33428dbf5a78b623247a2263c821317a3eb12d93/dev-docs/VALIDATION.md)
- [gyldan-core: VALIDATION.md](https://github.com/owebeeone/gyldan-core/blob/bb2dbf802a3a6512bd3c032efd9ba71c5af2a8fc/dev-docs/VALIDATION.md)
- [gyldan-engine: TESTING_CHECKPOINT.md](https://github.com/owebeeone/gyldan-engine/blob/bf0f990334cdb63ff98e9db141e0a5f70160ea7f/dev-docs/TESTING_CHECKPOINT.md)
- [gyldan-engine: VALIDATION.md](https://github.com/owebeeone/gyldan-engine/blob/bf0f990334cdb63ff98e9db141e0a5f70160ea7f/dev-docs/VALIDATION.md)
- [gyldan-files: VALIDATION.md](https://github.com/owebeeone/gyldan-files/blob/d31def7db4a7ba22580b56cd12f4050dfcee73d0/dev-docs/VALIDATION.md)
- [gyldan-gci: VALIDATION.md](https://github.com/owebeeone/gyldan-gci/blob/a994d5d8400a59d175a3f0e0951c093949e06d88/dev-docs/VALIDATION.md)
- [gyldan-generations: VALIDATION.md](https://github.com/owebeeone/gyldan-generations/blob/569238cd0e433540a40a62e20d5652e87d3f8553/dev-docs/VALIDATION.md)
- [gyldan-grow-list: VALIDATION.md](https://github.com/owebeeone/gyldan-grow-list/blob/e8d5d751ec74ae214f3932f7d0bc1b8bb1a2afaf/dev-docs/VALIDATION.md)
- [gyldan-journal: VALIDATION.md](https://github.com/owebeeone/gyldan-journal/blob/b5f749b799d4f9f1e759308bc151bb88dc659640/dev-docs/VALIDATION.md)
- [gyldan-key-encoding: VALIDATION.md](https://github.com/owebeeone/gyldan-key-encoding/blob/c47ececec62fbc5f6020056ae26af4bffc3acd93/dev-docs/VALIDATION.md)
- [gyldan-log: VALIDATION.md](https://github.com/owebeeone/gyldan-log/blob/1374a68f451a835cd024daa7e184bf6377bc8664/dev-docs/VALIDATION.md)
- [gyldan-mapped: VALIDATION.md](https://github.com/owebeeone/gyldan-mapped/blob/bacec82cf72eb2e3b1d8732bf5fb5b08d7f8cbca/dev-docs/VALIDATION.md)
- [gyldan-memory: VALIDATION.md](https://github.com/owebeeone/gyldan-memory/blob/d04b14f3ecc7095b60d5e3f03f3fbd1ccd1e2919/dev-docs/VALIDATION.md)
- [gyldan-object-table: VALIDATION.md](https://github.com/owebeeone/gyldan-object-table/blob/6f76af8c007204c37b6b5de5e3d2a61c86962b95/dev-docs/VALIDATION.md)
- [gyldan-python: STAGING_ROLLBACK_VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/5fb9aa47b7e62d9e8bc88ad55d2c38ab4415e296/dev-docs/STAGING_ROLLBACK_VALIDATION.md)
- [gyldan-python: VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/5fb9aa47b7e62d9e8bc88ad55d2c38ab4415e296/dev-docs/VALIDATION.md)
- [gyldan-query: VALIDATION.md](https://github.com/owebeeone/gyldan-query/blob/60dafe62ebe041b05ac704d5ac7dd6c27fbb2465/dev-docs/VALIDATION.md)
- [gyldan-radix-map: VALIDATION.md](https://github.com/owebeeone/gyldan-radix-map/blob/f72984b1296c816c3c36b287f2cc3eebd0f3e2d7/dev-docs/VALIDATION.md)
- [gyldan-shared: Validation.md](https://github.com/owebeeone/gyldan-shared/blob/25eae3e9af5ddd86cac0532367a03de5e553534e/dev-docs/Validation.md)
- [gyldan-shared-py: VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/69b7cf7b7556ca087841661d98fd0c2e09556484/dev-docs/VALIDATION.md)
- [gyldan-store: VALIDATION.md](https://github.com/owebeeone/gyldan-store/blob/43e37e36b8ebcda85492bd354a813ba06765a1d5/dev-docs/VALIDATION.md)
- [gyldan-test-py: VALIDATION.md](https://github.com/owebeeone/gyldan-test-py/blob/5181e286ea60ddec534a67541315923c5304ec1f/dev-docs/VALIDATION.md)
- [gyldan-testing: VALIDATION.md](https://github.com/owebeeone/gyldan-testing/blob/19f8213feb6093f35c292f2f10ac29cf15ed3174/dev-docs/VALIDATION.md)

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
