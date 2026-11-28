# Diagnostic logging

The native Shared plugin supplies database-scoped diagnostic logging. It captures
owned field values on the producer and performs formatting/delivery in the
native logging implementation. No Python delivery thread is created.

```python
import gyldan_shared as shared

with shared.Catalog("./data").open(name="library", log_level="debug") as database:
    path = shared.enable_logging(database, "debug")
    print(path)
    shared.set_log_level(database, "warning", category="files")
    shared.disable_logging(database)
```

`enable_logging` returns a `pathlib.Path`. The default output is under the
Shared files directory's `logs/`, named after the full root-journal filename
with `.log` appended. Use the returned path instead of reconstructing the native
layout in application code.

## Choose a directory

```python
with shared.Catalog("./data").open(name="library") as database:
    path = shared.enable_logging_in(database, "./diagnostics", level="info")
    print(path)
```

Missing log directories are created and existing output is appended. An
application must choose a writable destination and handle native I/O failures.
These diagnostic writes do not request database durability barriers.

## Automatic opening diagnostics

The Python plugin reads `GYLDAN_ENABLE_LOGS` before native opening/recovery.
Its accepted values are case-insensitive:

| Value | Effect |
| --- | --- |
| Unset, empty, `0`, `false`, `no`, `off` | Automatic logging disabled |
| `1`, `true`, `yes`, `on` | Warning threshold |
| `trace`, `debug`, `info`, `warning`, `error`, `critical` | Selected threshold |

An explicit `log_level` overrides the environment. `log_level="off"` suppresses
automatic output. `log_directory` selects the automatic destination when logging
is enabled. The C++ Log library does not impose this environment policy.

The CLI accepts a global option before the command:

```sh
gyldan-shared --catalog ./data --database library --log-level debug info
```

## Recovery diagnostics

Set `log_level="info"` on `Catalog.open()` to capture recovery activity
during the open. Shared logs replay and activation as `recovery.phase`
events. A failed native open logs `database.open_failed`. A format-lock
refusal happens before replay starts. Retain the exception's `reason`
alongside the log, because the event for a lock refusal identifies the
native-open phase and the exception carries `busy`.

## Thresholds and lifetime

The levels are trace, debug, info, warning, error, critical and off. Categories
currently accepted by the native Python control are `files`, `mapped`, `journal`
and `shared`; omit `category` to set the database default.

Disabling drains and joins the worker. Re-enabling may start another native
worker. Database close is terminal. Normal interpreter exit invokes cleanup for
enabled controls; forced termination cannot promise that cleanup ran.

Importing the plugin alone starts no worker. The first native operation loads
the extension; the first enablement starts delivery. Logging failures and logs
are diagnostic evidence, not a replacement for transaction outcome information.

See [errors](errors.md) when an operation's success is uncertain.
