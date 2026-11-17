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
