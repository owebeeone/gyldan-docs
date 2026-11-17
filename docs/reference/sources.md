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
| gyldan-base | [`bd12d35cea59`](https://github.com/owebeeone/gyldan-base/tree/bd12d35cea59c3b86b67cde13e740fa346e6cf02) | 8 |
| gyldan-bigint | [`457cfb91f478`](https://github.com/owebeeone/gyldan-bigint/tree/457cfb91f478bafc752de5c2983fbd026f5c7164) | 6 |
| gyldan-key-encoding | [`481c0e0b476b`](https://github.com/owebeeone/gyldan-key-encoding/tree/481c0e0b476b750ebfe2d14b95f6f68a0a4edb22) | 9 |
| gyldan-query | [`a2c095e19a67`](https://github.com/owebeeone/gyldan-query/tree/a2c095e19a67364dc489c9af6f0380a69ea5e617) | 9 |
| gyldan-store | [`cc7a9d06ba28`](https://github.com/owebeeone/gyldan-store/tree/cc7a9d06ba284de27148745a6ff050dee1fd902b) | 9 |
| gyldan-radix-map | [`54a4fd2c1ebf`](https://github.com/owebeeone/gyldan-radix-map/tree/54a4fd2c1ebf2daa3d915f7f12641b74d84c5db1) | 8 |
| gyldan-object-table | [`d254be6f572b`](https://github.com/owebeeone/gyldan-object-table/tree/d254be6f572be3b60a48fe539c85e1385a14e579) | 9 |
| gyldan-bplus-tree | [`f73aa5cc8212`](https://github.com/owebeeone/gyldan-bplus-tree/tree/f73aa5cc821242d17f8a1a545abf062c98c5ce25) | 9 |
| gyldan-grow-list | [`f91dc4d11560`](https://github.com/owebeeone/gyldan-grow-list/tree/f91dc4d11560904c39796ba2257f8f88c9cd9585) | 9 |
| gyldan-generations | [`9bea5e4c9dfd`](https://github.com/owebeeone/gyldan-generations/tree/9bea5e4c9dfd814995d63004e0a076f6920806c4) | 11 |
| gyldan-files | [`468f27067023`](https://github.com/owebeeone/gyldan-files/tree/468f27067023921fd6598538355acec081118505) | 10 |
| gyldan-catalog | [`3605ca9d299f`](https://github.com/owebeeone/gyldan-catalog/tree/3605ca9d299f643852c4c4d55df6a3d3e5c80e3b) | 10 |
| gyldan-journal | [`0c6ab2390eff`](https://github.com/owebeeone/gyldan-journal/tree/0c6ab2390effbc57cec51f282d864e6581b5a900) | 11 |
| gyldan-mapped | [`513f1e7fbb2c`](https://github.com/owebeeone/gyldan-mapped/tree/513f1e7fbb2ce9432571dc15b1b3ca7f80d24293) | 11 |
| gyldan-core | [`9b5cca6048c6`](https://github.com/owebeeone/gyldan-core/tree/9b5cca6048c65308d6b634437c5eec931bf5de07) | 19 |
| gyldan-engine | [`5a3731af9218`](https://github.com/owebeeone/gyldan-engine/tree/5a3731af92186f3bbd0c3860aa57e118f71866e2) | 12 |
| gyldan-memory | [`392b71885e31`](https://github.com/owebeeone/gyldan-memory/tree/392b71885e3191185ff659a7427c2c5ffc58a472) | 7 |
| gyldan-shared | [`13f2f4415bed`](https://github.com/owebeeone/gyldan-shared/tree/13f2f4415bed089fb49765bb9c80490dad3705d3) | 11 |
| gyldan-log | [`a165d7f12d2e`](https://github.com/owebeeone/gyldan-log/tree/a165d7f12d2ef4d052a1f438b78e7ec79514ac18) | 8 |
| gyldan-testing | [`5e3f3ad7b133`](https://github.com/owebeeone/gyldan-testing/tree/5e3f3ad7b133db968ceb0c5a52401e21f7ace643) | 8 |
| gyldan-shared-py | [`21265f215dc8`](https://github.com/owebeeone/gyldan-shared-py/tree/21265f215dc85935001524e41fa79b1bc69fc6b3) | 21 |
| gyldan-core-py | [`06276f31f580`](https://github.com/owebeeone/gyldan-core-py/tree/06276f31f580d49fb4b6b7615a1f2b745caafc7d) | 16 |
| gyldan-python | [`5fb9aa47b7e6`](https://github.com/owebeeone/gyldan-python/tree/5fb9aa47b7e62d9e8bc88ad55d2c38ab4415e296) | 17 |
| gyldan-test-py | [`5181e286ea60`](https://github.com/owebeeone/gyldan-test-py/tree/5181e286ea60ddec534a67541315923c5304ec1f) | 7 |
| gyldan-gci | [`a994d5d8400a`](https://github.com/owebeeone/gyldan-gci/tree/a994d5d8400a59d175a3f0e0951c093949e06d88) | 5 |
| gyldan-wz | [`17d359fd0fa8`](https://github.com/owebeeone/gyldan-wz/tree/17d359fd0fa83fdaaaae45fe7b438551d52c115b) | 4 |

## Owner validation records

- [gyldan-bplus-tree: VALIDATION.md](https://github.com/owebeeone/gyldan-bplus-tree/blob/f73aa5cc821242d17f8a1a545abf062c98c5ce25/dev-docs/VALIDATION.md)
- [gyldan-catalog: VALIDATION.md](https://github.com/owebeeone/gyldan-catalog/blob/3605ca9d299f643852c4c4d55df6a3d3e5c80e3b/dev-docs/VALIDATION.md)
- [gyldan-core: VALIDATION.md](https://github.com/owebeeone/gyldan-core/blob/9b5cca6048c65308d6b634437c5eec931bf5de07/dev-docs/VALIDATION.md)
- [gyldan-engine: TESTING_CHECKPOINT.md](https://github.com/owebeeone/gyldan-engine/blob/5a3731af92186f3bbd0c3860aa57e118f71866e2/dev-docs/TESTING_CHECKPOINT.md)
- [gyldan-engine: VALIDATION.md](https://github.com/owebeeone/gyldan-engine/blob/5a3731af92186f3bbd0c3860aa57e118f71866e2/dev-docs/VALIDATION.md)
- [gyldan-files: VALIDATION.md](https://github.com/owebeeone/gyldan-files/blob/468f27067023921fd6598538355acec081118505/dev-docs/VALIDATION.md)
- [gyldan-gci: VALIDATION.md](https://github.com/owebeeone/gyldan-gci/blob/a994d5d8400a59d175a3f0e0951c093949e06d88/dev-docs/VALIDATION.md)
- [gyldan-generations: VALIDATION.md](https://github.com/owebeeone/gyldan-generations/blob/9bea5e4c9dfd814995d63004e0a076f6920806c4/dev-docs/VALIDATION.md)
- [gyldan-grow-list: VALIDATION.md](https://github.com/owebeeone/gyldan-grow-list/blob/f91dc4d11560904c39796ba2257f8f88c9cd9585/dev-docs/VALIDATION.md)
- [gyldan-journal: VALIDATION.md](https://github.com/owebeeone/gyldan-journal/blob/0c6ab2390effbc57cec51f282d864e6581b5a900/dev-docs/VALIDATION.md)
- [gyldan-key-encoding: VALIDATION.md](https://github.com/owebeeone/gyldan-key-encoding/blob/481c0e0b476b750ebfe2d14b95f6f68a0a4edb22/dev-docs/VALIDATION.md)
- [gyldan-log: VALIDATION.md](https://github.com/owebeeone/gyldan-log/blob/a165d7f12d2ef4d052a1f438b78e7ec79514ac18/dev-docs/VALIDATION.md)
- [gyldan-mapped: VALIDATION.md](https://github.com/owebeeone/gyldan-mapped/blob/513f1e7fbb2ce9432571dc15b1b3ca7f80d24293/dev-docs/VALIDATION.md)
- [gyldan-memory: VALIDATION.md](https://github.com/owebeeone/gyldan-memory/blob/392b71885e3191185ff659a7427c2c5ffc58a472/dev-docs/VALIDATION.md)
- [gyldan-object-table: VALIDATION.md](https://github.com/owebeeone/gyldan-object-table/blob/d254be6f572be3b60a48fe539c85e1385a14e579/dev-docs/VALIDATION.md)
- [gyldan-python: STAGING_ROLLBACK_VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/5fb9aa47b7e62d9e8bc88ad55d2c38ab4415e296/dev-docs/STAGING_ROLLBACK_VALIDATION.md)
- [gyldan-python: VALIDATION.md](https://github.com/owebeeone/gyldan-python/blob/5fb9aa47b7e62d9e8bc88ad55d2c38ab4415e296/dev-docs/VALIDATION.md)
- [gyldan-query: VALIDATION.md](https://github.com/owebeeone/gyldan-query/blob/a2c095e19a67364dc489c9af6f0380a69ea5e617/dev-docs/VALIDATION.md)
- [gyldan-radix-map: VALIDATION.md](https://github.com/owebeeone/gyldan-radix-map/blob/54a4fd2c1ebf2daa3d915f7f12641b74d84c5db1/dev-docs/VALIDATION.md)
- [gyldan-shared: Validation.md](https://github.com/owebeeone/gyldan-shared/blob/13f2f4415bed089fb49765bb9c80490dad3705d3/dev-docs/Validation.md)
- [gyldan-shared-py: VALIDATION.md](https://github.com/owebeeone/gyldan-shared-py/blob/21265f215dc85935001524e41fa79b1bc69fc6b3/dev-docs/VALIDATION.md)
- [gyldan-store: VALIDATION.md](https://github.com/owebeeone/gyldan-store/blob/cc7a9d06ba284de27148745a6ff050dee1fd902b/dev-docs/VALIDATION.md)
- [gyldan-test-py: VALIDATION.md](https://github.com/owebeeone/gyldan-test-py/blob/5181e286ea60ddec534a67541315923c5304ec1f/dev-docs/VALIDATION.md)
- [gyldan-testing: VALIDATION.md](https://github.com/owebeeone/gyldan-testing/blob/5e3f3ad7b133db968ceb0c5a52401e21f7ace643/dev-docs/VALIDATION.md)

## Qualification scope

An API snapshot is not a claim that every working-tree edit has passed every
test. Each owner record identifies its tested source and limits. Engine/Memory's
working checkpoint reports 1,360 cases in 24 configurations; Shared's archived E
checkpoint reports 1,104 cases, and its provider archives report 5,918. Those
figures do not automatically qualify later logging or Python model-bridge work.

The newer native Python scripting/CLI expansion records local Windows Debug
25 passes plus one creation-capability skip, WSL Debug 26 passes, and a strict
MSVC Release extension build. Its earlier seven-profile matrix covers the
initial catalog/logging surface. Rosetta x86 Mac execution is not native Intel
hardware evidence. Windows durable recursive-directory creation remains a Files
limitation. Controlled fault tests do not certify every physical power cut.

## Repository map

The map below is the committed workspace map at the recorded `gyldan-wz`
revision. It describes architecture/status as surveyed then; the validation
records above define the exact qualification boundaries.

![Gyldan repository map](repo-map.svg)
