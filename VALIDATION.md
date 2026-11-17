# Documentation validation

18 November 2026. This record qualifies the documentation site and its selected
examples, not every native database component or an unfinished adapter.

## Site and provenance

- `python tools/build.py` passes strict MkDocs generation and rendered link
  validation, including fragments, local assets, navigation and search.
- Twelve documentation regressions pass: Markdown Python fences and three
  standalone examples parse; source byte tampering, revision mismatch, source
  relabeling, unknown repositories, missing revisions, broken paths/anchors and
  empty search output are detected.
- The source bundle verifies 264 files from 26 pinned member/workspace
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
Shared persistence. The native Core Py/YIDL adapter is active work in another
owner's source tree and is not qualified by these example results.

## Hosting

The private `owebeeone/gyldan-docs` repo exists and has an SSH origin registered
through gwz. The owner approved a public rendered site with private source.
GitHub's Pages creation API returned HTTP 422 because the account's plan does
not support Pages for this private repo. The deployment workflow therefore
requires `PAGES_ENABLED=true` after hosting becomes available. It does not change
repository visibility automatically.
After the refusal, the owner explicitly chose to keep the built website
unpublished. No Pages deployment is claimed or enabled.
