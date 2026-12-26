# CLI reference

This page is generated from committed owner sources bundled with this site.
The [source inventory](sources.md) lists the bundled repositories; later
working-tree changes are outside this reference.

Source: [gyldan-shared-py: src/gyldan_shared/cli.py](https://github.com/owebeeone/gyldan-shared-py/blob/main/src/gyldan_shared/cli.py).

The wheel installs `gyldan-shared`; `python -m gyldan_shared` is equivalent.
Global options precede the command. These signatures/options are generated
directly from the bundled argparse construction, with no native extension load.

```text
gyldan-shared [GLOBAL OPTIONS] COMMAND [COMMAND OPTIONS]
```

## Global options

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `--catalog` | '.' | directory containing native database files |
| `--database` | unset | database name (required when the catalog has several databases) |
| `--handle` | 'main' | logical root label, or an existing child UUID |
| `--log-level` | unset |  Choices: off, trace, debug, info, warning, error, critical. |
| `--max-decode-items` | unset | journal reader item budget per document (default: 500,000) |
| `--max-decode-record-bytes` | unset | journal reader document size limit in bytes (default: 16 MiB) |
| `--max-decode-string-bytes` | unset | journal reader string size limit in bytes (default: 8 MiB) |
| `--max-pending-transactions` | unset | maximum pending journal transactions (default 1,000,000) |
| `--max-pending-record-bytes` | unset | pending journal record budget in bytes (default 2 GiB) |

## Commands

### `create`

create a database and its builtin schema.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `NAME` | required |  |
| `--bplus-node-size` | 14 | B+ node capacity, at least 2 |
| `--radix-node-size` | 32 | radix node width, at least 2 |
| `--allow-best-effort-directory-creation` | False | allow creation on local ReFS without confirmed directory durability |
| `--quiet-warnings` | False | hide creation warnings on stderr |

### `databases`

inventory this catalog.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |

### `info`

show database identity and current handle version.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |

### `audit-structure`

check live structural bindings in readable captures.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `--scope` | [] | limit evidence to these handle IDs (repeatable) Repeat this option for each value. |

### `handles`

list handles and their parents, starting at Main.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |

### `handles-unused`

list handles that have no children and that nothing has open.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |

### `handle-status`

show whether a handle is active, waiting or deleted.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `ID` | required |  |

### `handle-delete`

permanently delete one handle and its files.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `ID` | required | handle UUID; Main and handles with children are refused |
| `--wait` | 0 | how long to wait for open readers to release the files (default: 0) |

### `versions`

list committed changes in the selected handle, newest first.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |

### `concepts`

list concept definitions.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `--at` | unset | read-only change number, or 'previous'; never rewinds the database |
| `--limit` | unset |  |
| `--offset` | 0 |  |

### `list`

list instances of a concept.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `CONCEPT` | required |  |
| `--at` | unset | read-only change number, or 'previous'; never rewinds the database |
| `--limit` | unset |  |
| `--offset` | 0 |  |

### `show`

show one instance by UUID.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `ID` | required |  |
| `--at` | unset | read-only change number, or 'previous'; never rewinds the database |

### `define`

create a concept and its property definitions atomically.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `NAME` | required |  |
| `--properties` | '{}' | JSON object: property name to type/metadata |
| `--properties-file` | unset | UTF-8 JSON property definitions |
| `--extends` | [] |  Repeat this option for each value. |

At most one of `--properties`, `--properties-file`.

### `add`

add a record.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `CONCEPT` | required |  |
| `--values` | unset | JSON object of scalar property values |
| `--file` | unset | read values from UTF-8 JSON, avoiding shell quoting |

Exactly one of `--values`, `--file`.

### `set`

update scalar properties.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `ID` | required |  |
| `--values` | unset | JSON object of scalar property values |
| `--file` | unset | read values from UTF-8 JSON, avoiding shell quoting |

Exactly one of `--values`, `--file`.

### `remove-property`

remove one scalar or keyed value (not an instance).

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `ID` | required |  |
| `PROPERTY` | required |  |
| `--key` | unset | JSON scalar or tagged real key, e.g. a quoted UUID string |

### `folders-install`

install FolderEntry and Folder schema once.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |

### `folder-create`

create a Folder instance.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `NAME` | required |  |

### `folder-add`

add/remove folder membership.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `FOLDER` | required | Folder instance UUID |
| `ENTRY` | required | FolderEntry-derived instance UUID |

### `folder-remove`

add/remove folder membership.

| Argument or option | Default / requirement | Meaning |
| --- | --- | --- |
| `-h, --help` | — | show this help message and exit |
| `FOLDER` | required | Folder instance UUID |
| `ENTRY` | required | FolderEntry-derived instance UUID |

## Results, exit status and history

Successful output is JSON on stdout. Usage errors exit 2; ordinary operation/input
failures exit 1 with diagnostics on stderr; success and help exit 0. Modifying
model commands return `id` and the operation's acknowledged `change`. For property
removal, membership changes and folder schema installation, `id` is null.

Reads open a read-only session. Each modifying model command opens one transaction.
Historical `--at NUMBER` and `--at previous` open read-only views; they never
restore or rewrite current data. Numbers are local to the selected handle.
`previous` means the previous transaction in that handle, not the last change to
the requested record. A no-op need not advance the change number.

Lists return records with `id`, `concept`, `properties` and `keyed`; `info` returns
the database identity and ancestry version pairs. `databases` returns the catalog
inventory with problems preserved. Reference values use `{"$ref": "UUID"}` and
bigints use `{"$bigint": "decimal text"}`. File inputs are UTF-8 JSON objects.
Duplicate fields and nonstandard NaN/Infinity values in schema/data input are
refused. `--limit` bounds output; current pagination still scans identities.

Creation preserves native capability refusals. Strict fresh Windows creation
requires local NTFS and refuses ReFS and unqualified routes by default;
`--allow-best-effort-directory-creation` opts in to best-effort creation on local
ReFS (see [Windows ReFS](../operations/windows-refs.md)). The
captured provider baseline records expected Windows creation skips. See
[platform capabilities](../operations/platforms.md). No force flag substitutes an in-memory database.
Complete instance deletion, bulk imports, general query expressions, child/merge
commands and destructive restore are not exposed by this CLI.
