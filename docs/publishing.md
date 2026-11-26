# Build and publish this site

`gyldan-docs` owns the product documentation site. Its GitHub repository is
private. The owner has chosen to keep the built site unpublished for now.
Source-repository privacy and Pages-site visibility are separate settings.

## Local preview

From `gyldan-docs`, create and activate a Python 3.12+ virtual environment:

```sh
python -m pip install -r requirements.txt
python tools/build.py
python -m mkdocs serve
```

Open the localhost address printed by MkDocs. `site/` is generated output and
should not be hand-edited or committed. The validation command checks source
hashes, generated-reference freshness, documentation-tool regressions, strict
Markdown/navigation links, rendered HTML fragments and search output.

## Source ownership and updates

Component owners maintain implementation-facing API docs and tested examples.
This repo maintains tutorials, explanations, operational guides and navigation.
Selected authoritative input files are copied from committed revisions with
explicit provenance:

```sh
python tools/sync_sources.py --workspace ..
python tools/generate_reference.py
python tools/build.py
```

## Run the examples

The build parses every example but does not execute one, because execution
needs the Gyldan packages and a native build. Run them separately, with an
interpreter that can import `gyldan`, `gyldan_core`, `gyldan_testing` and
`gyldan_shared`:

```sh
python tools/run_examples.py
```

It runs each script under `examples/` in a fresh temporary directory, against
the Reference provider and the native Shared provider where the script offers
both. It also executes, in order, the Python blocks of the pages whose examples
form one sequence: the read index page, the migration reference and the
migration tutorial. Run it after changing an example or a page it covers, and
record the environment in `VALIDATION.md`.

Review `source-manifest.json`, the selected files under `vendor/`, regenerated
reference pages and any narrative changes together. The normal build verifies
these snapshots without network access to the component repos. A source refresh
does not requalify native database behavior; use the owner's test evidence.

## GitHub Pages

The workflow in `.github/workflows/pages.yml` builds changes on pull requests and
`main` pushes. After Pages hosting is configured, set the repository variable
`PAGES_ENABLED=true`; successful `main` builds then deploy the `site/` artifact.
The deploy job uses the `github-pages` environment, Pages write permission and
an OIDC token. It needs no component-repository token or native database binary.
Actions are pinned to immutable commits.

GitHub's Pages setting must use **GitHub Actions** as the source. Hosting a
public site from a private repo requires a GitHub plan that supports Pages for
private repositories. A hosting-plan refusal must be resolved on the account;
the workflow does not make the repository public or silently switch hosts.

On 18 November 2026, GitHub's Pages creation API returned HTTP 422:
"Your current plan does not support GitHub Pages for this repository."
The source repo remains private. The Pages deployment gate is therefore off;
build validation and site artifact generation remain available.
The owner subsequently chose to leave the built website unpublished rather
than change repository visibility or hosting. Publishing requires a new explicit
decision as well as an eligible account/hosting configuration.

After the account supports private-repository Pages, a maintainer can run:

```sh
gh api repos/owebeeone/gyldan-docs/pages --method POST -f build_type=workflow
gh variable set PAGES_ENABLED --body true --repo owebeeone/gyldan-docs
gh workflow run pages.yml --ref main --repo owebeeone/gyldan-docs
```

This publishes a **public** site while retaining private repository visibility.
Use the existing site's settings rather than recreating it if Pages is already
configured. Changing source visibility or moving deployment to another repo
requires an explicit hosting decision.

The intended project-site address, currently unpublished, is
<https://owebeeone.github.io/gyldan-docs/>. A new successful deployment replaces
the development edition. A stable versioned edition should use a coordinated
release manifest and retained output rather than tracking changing component
branches implicitly.

## Reproduce and review a change

1. Edit source Markdown, component snapshot selection or generation tooling.
2. Regenerate affected references, then run `python tools/build.py`.
3. Inspect the local preview, including navigation, code blocks and search.
4. Commit and push through gwz. Review the build and deployment outcomes.
5. Verify the live URL before describing the website as published.
