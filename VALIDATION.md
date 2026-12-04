# Documentation validation

18 November 2026. This record qualifies the documentation site and its selected
examples. Native platform results below retain their own source qualification.

## Site and provenance

- `python tools/build.py` passes strict MkDocs generation and rendered link
  validation, including fragments, local assets, navigation and search.
- Twelve documentation regressions pass: Markdown Python fences and three
  standalone examples parse; source byte tampering, revision mismatch, source
  relabeling, unknown repositories, missing revisions, broken paths/anchors and
  empty search output are detected.
- The source bundle verifies 266 files from 26 pinned member/workspace
  revisions. Generated references match the pinned Python AST and C++ sources.
- The generated CLI reference includes all 15 commands from its source parser.
- A real Chrome preview rendered the home page and navigation correctly;
  searching for transactions returned matching guides and reference sections.

The final site contains 39 authored/generated Markdown pages, two additional
theme HTML pages and three downloadable Python examples. The authoritative
rendered page/reference counts are emitted by `tools/check_site.py` on each build.

## Executed examples

### 4 December 2026, bytes values and queries

The [bytes tutorial](docs/tutorials/bytes-queries.md) ran block by block on
Windows x64, CPython 3.13.5, with the installed bytes-capable native Shared
and object-layer alpha packages. The example created a fresh NTFS catalog,
verified rollback on a rejected byte length, and ran its queries after a
read-only reopen. All eleven printed result rows matched the tutorial transcript.
Separate CLI checks wrote and retrieved the documented Base64 tags `AP8=`
and the empty string and read the resulting raw value through typed Python.

`python tools/run_examples.py` passed all 11 entries in the same environment.
The strict site build passed 16 documentation tests and verified 50 HTML pages,
15,404 local references and the search index with the existing source bundle.

### 28 November 2026, runtime layout and recovery examples

On WSL ext4 with GCC 14 and CPython 3.14.4, `python tools/run_examples.py`
passed all 10 examples against the newly installed wheels. The public tree
layout snippets also ran in a fresh catalog. They verified independent root
and child sizes and confirmed that a healthy reopen keeps the stored layout.

A separate installed-wheel check replayed a version 1 journal from an
earlier build into a version 4 root. It verified the committed data and
journal bytes, the `busy` refusal under a reader in another process, and
successful recovery after the reader closed. Diagnostics captured
`recovery.phase` and `database.open_failed`. The installed Shared Python
suite passed 190 tests with 7 skips.

### 26 November 2026, read index and migration examples

`python tools/run_examples.py` ran 10 examples with 0 failures on macOS
(arm64, Apple Clang 21, CPython 3.13.12):

- `examples/library.py` on the Reference and native Shared providers,
  `examples/object_layer.py` and `examples/native_library.py`;
- `examples/read_index.py` on a fresh native catalog: the index is on by
  default, a repeated read is served with no fetch, a commit is absorbed
  without a restart, and reads agree with the index switched off and on;
- `examples/schema_migrations.py` on the Reference provider and on a fresh
  native Shared database;
- every Python block, in order, of `docs/operations/read-index.md`,
  `docs/reference/migrations.md` and `docs/tutorials/schema-migrations.md`.

The packages were not installed wheels. `gyldan-python`, `gyldan-core-py`,
`gyldan-test-py` and the Python part of `gyldan-shared-py` were imported from
the workspace sources at the revisions in `source-manifest.json`. The native
extension was compiled from `gyldan-shared-py/native/module.cpp` against the
workspace headers at those revisions, linked with static libraries from an
earlier local build of workspace revision `f73f053`. No other platform ran
these examples.

### Earlier runs

- `examples/library.py --backend reference` passes using the existing installed
  Windows CPython 3.13 object-layer/reference-provider environment. It exercises
  generated Author/Book classes, references, queries, folders, rollback, updates
  and historical views. Its returned data changes were 5 and 6.
- `examples/object_layer.py` passes in the same environment, including generated
  classes, query selection and folder membership.
- The native Library workflow, preserved as `examples/native_library.py`, passes
  against the existing installed WSL GCC/CPython 3.14 Shared wheel in a fresh
  temporary catalog. References, folder membership, rollback, update, history
  and native reopening assertions pass; its data changes were 4 and 5.

The reference provider is explicitly selected; it is not presented as native
Shared persistence. The generated-class Library now also has an explicit native
Shared backend.

- `examples/library.py --backend shared --path FRESH_PATH --database library`
  passes against the qualified WSL GCC Debug installed wheel (CPython 3.14.4,
  x86-64). It verifies generated Author/Book classes, native queries, references,
  folder membership, rollback and historical reads, then closes and reopens by
  database UUID read-only and verifies those persisted objects again. Its data
  changes were 6 and 7. No packages were changed in the qualified environment.
- The refreshed `--backend reference` route also passes in the installed Windows
  reference environment, with data changes 5 and 6. This check does not exercise
  native file creation.

## Schema migration tutorial

25 November 2026. All five Python blocks in
`docs/tutorials/schema-migrations.md` passed in order in one fresh Reference
database. The run used Windows CPython 3.13.5 and the isolated package install
from the [qualified migration checkpoint](docs/reference/migrations.md).
It exercised publication, live conversion rollback, bulk conversion,
fixed records, a compatible default, stopped and strict assessments,
validator retention, and a rejected reassignment followed by a valid repair.
Both handles were idle at the end of the run.

`python tools/build.py` passed bundled provenance and generated reference
checks, all 15 documentation tests, strict MkDocs and rendered link and search
checks for 44 HTML pages. Chrome checks at 390 and 1440 pixels confirmed
that both new pages render their guidance without page-level overflow.

## Graph queries and active watches

25 November 2026. Ran the Python blocks from the component's
`docs/graph-queries-and-watches.md` with Windows CPython 3.13.5 and the
qualified migration checkpoint's installed packages. The Reference example
verified parameterized traversal, a missing reference, metadata-only updates,
and removal from a selection. The Native Shared example used an existing
catalog seeded by the native fixture. It verified a snapshot, a live patch,
checkpoint recovery after a disconnected write, and an exact-version read.
The seeded route exercises an existing catalog and does not qualify native
fresh creation. The Reference guide also passed in a new virtual environment
after installing the source packages listed in the guide.

Author-run review probes exercised a delayed notification after startup and
resume, duplicate and skipped patch bases, incompatible ancestry, unavailable
history, cancellation before and after read settlement, and independent
reader and change-handle cleanup. Both providers passed keyed collection
reads at the delivered version, metadata-only updates after a keyed edit,
and coherent fixed-version evaluation with a writer commit during Reference
evaluation. The Gyld gateway's Concepts test passed its old-scope closure
and stale-revision refusal checks. Browser authorization invalidation was
checked against the pinned source, without running the browser client.

The Windows Native Shared run finished in 7 minutes 25 seconds with 42
passes and 40 deselections. The command ran from the workspace root with
the qualified installed packages and native fixture configured.

```bash
stage=gyldan-shared-py/build/native/migration-cow-merge-r2-verified
export PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$(cygpath -aw "$stage")"
export GYLDAN_SHARED_PY_FIXTURE="$(cygpath -aw "$stage/shared_py_fixture.exe")"
export GYLDAN_VALIDATOR_NATIVE="$(cygpath -aw .gwz/gyldan-docs-check/Lib/site-packages/gyldan_validator/_native/gyldan_validator.dll)"
python_check=gyldan-shared-py/build/native/migration-preflight-env/Scripts/python.exe
"$python_check" -m pytest -q -p no:cacheprovider gyldan-shared-py/tests/test_changes.py \
  gyldan-shared-py/tests/test_core_provider.py -k 'test_changes or TestNativeLens'
```

After the review corrections, collect-only selected those same 42 cases and
the focused `test_changes.py` run passed all 13. For another build, use its
matching installed packages and the `shared_py_fixture` executable built by
the Shared Py CMake test configuration.

`python tools/build.py` passed all 15 documentation tests, strict MkDocs,
and rendered link and search checks for 45 HTML pages. The component site
passed `python -m mkdocs build --strict`. Chrome verified the component
guide, Python reference and documentation-site overview at 390 and 1440
pixels without page-level overflow.

## Native adapter evidence refresh

The Shared Py owner reported final baseline qualification on 18 November:
2,024 passes, 16 expected Windows fresh-creation skips, no failures/errors,
15 aliases, 30 Debug/Release configurations and 11 distinct OS/compiler/filesystem
combinations. The non-Pi source snapshot is
`8d74f9599b25b788934eee0102cb312771428b5efefbe6cf5181ad686dfb1992`;
the final Pi snapshot is
`fda49587258b671808ec8edb671138e4161b49ad5d0985e7b6540d5dacd99e83`.
The owner confirmed that Shared Py commit `69b7cf7` has all 12 `native/` and
`src/` files byte-identical to the qualified runtime, with no added/removed
runtime files. Its CMake, package metadata and check tool also match the final
Pi capture. The capture difference was timeout configuration and documentation.

Final validation/handoff addenda were uncommitted at this refresh, so the source
bundle retains the older committed report. The final numbers are explicitly
owner-reported evidence. The Windows directory-creation fix and its later Files
and Shared changes are outside this baseline; their separate local acceptance
does not alter the baseline's skips.

## Hosting

The private `owebeeone/gyldan-docs` repo exists and has an SSH origin registered
through gwz. The owner approved a public rendered site with private source.
GitHub's Pages creation API returned HTTP 422 because the account's plan does
not support Pages for this private repo. The deployment workflow therefore
requires `PAGES_ENABLED=true` after hosting becomes available. It does not change
repository visibility automatically.
After the refusal, the owner explicitly chose to keep the built website
unpublished. No Pages deployment is claimed or enabled.
