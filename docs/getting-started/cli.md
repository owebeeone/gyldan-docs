# CLI quickstart

The native wheel installs `gyldan-shared`. `python -m gyldan_shared` runs the same
commands. Global options go before the command. Successful operations print
JSON; errors print to stderr and return a nonzero exit code.

Use a fresh catalog/database for this walkthrough. Fresh creation has the same
platform capability requirements as Python; see [installation](installation.md).

## Create, inspect and reopen

```sh
gyldan-shared --catalog ./cli-data create example
gyldan-shared --catalog ./cli-data databases
gyldan-shared --catalog ./cli-data --database example info
gyldan-shared --catalog ./cli-data --database example concepts
```

Each command opens and closes its own session. Therefore `info` already
demonstrates reopening the database created by the first command. With several
databases in the catalog, select the intended name with `--database`.

## Define a concept and add a record

```sh
gyldan-shared --catalog ./cli-data --database example define Book --properties '{"title":"string","pages":"number"}'
gyldan-shared --catalog ./cli-data --database example add Book --values '{"title":"Dune","pages":412}'
gyldan-shared --catalog ./cli-data --database example list Book --limit 10
```

The property type-name shorthand creates optional properties. `add` returns the
record UUID in `id` and its successful commit number in `change`.

Shell quoting varies, especially between Windows shells. To avoid it, save the
following as a UTF-8 file named `book.json`:

```json
{"title": "The Hobbit", "pages": 310}
```

Then run:

```sh
gyldan-shared --catalog ./cli-data --database example add Book --file book.json
```

`define --properties-file schema.json` similarly reads property definitions from
a file. Inputs must be JSON objects; duplicate fields and nonstandard numeric
constants are refused for schema and record inputs.

## Update and read history

Replace `DUNE_UUID` with the `id` printed when Dune was added:

```sh
gyldan-shared --catalog ./cli-data --database example set DUNE_UUID --values '{"pages":500}'
gyldan-shared --catalog ./cli-data --database example show DUNE_UUID
gyldan-shared --catalog ./cli-data --database example show DUNE_UUID --at previous
gyldan-shared --catalog ./cli-data --database example versions
```

Immediately after that update, the current record has 500 pages and the previous
transaction view has 412. If other transactions have occurred, use the specific
earlier number from `versions`. `--at` never rewinds or restores current data.

The root handle label defaults to `main`. `--handle` can select another existing
handle; child creation and merge commands are not part of this CLI surface.
`list` is a committed snapshot scan, and its limit bounds returned records
rather than the number of identities scanned.

## Discover commands

```sh
gyldan-shared --help
gyldan-shared define --help
gyldan-shared list --help
```

Help does not open storage or load the native extension. The CLI also provides
folder schema installation, membership changes and property removal. Learn
their semantics in [Folders](../concepts/folders.md) before using them in a data
workflow.
