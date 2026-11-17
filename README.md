# gyldan-docs

The GyldanDB product documentation and prepared GitHub Pages site. The repository
is private. The owner has chosen to keep the built website unpublished for now.

The site leads with YIDL-generated Python classes, with installation guides,
Library and CLI tutorials, model explanations, operational guidance, references and an
architecture tour. Component repositories remain the authoritative owners of API
source, runnable implementation examples and validation evidence.

## Build locally

Python 3.12+:

```sh
python -m venv .venv
# Activate .venv using your shell's normal command.
python -m pip install -r requirements.txt
python tools/build.py
python -m mkdocs serve
```

The build checks bundled source hashes and generated references, tests the
documentation tools, then builds the site in strict mode. Open the local URL
printed by `mkdocs serve`. Rendered output is under `site/` and is ignored.
The intended Pages address is <https://owebeeone.github.io/gyldan-docs/>;
it is not currently published.

## Refresh authoritative sources

From this workspace member:

```sh
python tools/sync_sources.py --workspace ..
python tools/generate_reference.py
python tools/build.py
```

Updates explicitly read committed member revisions, record their full commit
IDs and hashes in `source-manifest.json`, and bundle selected documentation/API
files under `vendor/`. Review the changed manifest, reference output and
narrative compatibility together. No scratch/build directories, host-login
configuration or credentials are imported. Published builds need only this repo.

## Publishing

`.github/workflows/pages.yml` validates pull requests and builds `main` pushes.
Deployment additionally requires the repository variable `PAGES_ENABLED=true`
after the account supports Pages for this private repo. A manual workflow
dispatch also builds the current branch. See [publishing](docs/publishing.md).

Workspace registration, staging, commits and pushes use **gwz** from the parent
workspace. Do not edit `gwz.conf` manually. This repository has no runtime
dependency on the database and no private-repository fetch token is required
for its Pages workflow.
