# Recovery, preservation and backups

Shared's transaction journal is authoritative input to its native open/recovery
controller. Diagnostic logs are not replay input. A historical model view is not
a standalone backup of the database files.

## Normal reopening

Use the public open path so inventory, identity, journal validation and
working-set checks run together:

```python
from gyldan_shared import Catalog

with Catalog("./data").open(name="library") as database:
    print(database.database_id())
```

Shared can catch up a working set from validated journal state, rebuild a
candidate, and activate a validated replacement. The native implementation also
contains certified sealed-prefix restart and exact damaged-segment repair.
Applications should use that controller rather than infer a repair from file
timestamps, filenames or an apparently newer transaction number.

Read-only opening is not a promise to perform every writable recovery action.
If the available state cannot satisfy read-only admission, the provider may
refuse it. Keep the original error and its context.

## If opening refuses

1. Stop repeated open/write attempts and preserve the exact error.
2. Inventory the catalog through the public API and record its diagnostics.
3. Preserve the complete associated storage and journals before attempting
   maintenance. Avoid changing names or deleting files to make inventory pass.
4. Establish whether the installed component versions match the expected format
   and whether the refusal is missing input, corruption, ambiguity, unsupported
   capability or a current writer.
5. Use a documented, version-qualified recovery entry point or obtain maintainer
   guidance. Record the selected database/unit and resulting recovery disposition.

The native Python CLI currently exposes ordinary opening, inspection and
historical reads. It has no general `repair`, `restore` or journal-surgery
command. C++ recovery collaborators have proof, authority and identity contracts;
their lower-level methods are not an operator script to invoke selectively.

## Backup support boundary

There is no qualified one-command backup/restore workflow in the current native
CLI. Do not treat copying a few segment files, a root file or only the newest
journal as a complete backup. A live copy can combine files from different
publication states and omit required journal or ancestry input.

Before relying on a backup procedure, qualify all of these for the exact release:

- The mechanism establishes one consistent capture across every required file
  and unit, or runs with all relevant writers stopped and sessions closed.
- The capture includes required journals, native identities and ancestry inputs.
- Retained files cannot be replaced or reclaimed while the capture is assembled.
- Restore is exercised in a separate location using normal inventory/opening.
- Database identity, selected versions, schema, records, references and future
  writable continuation are checked after restore.

A cold filesystem copy or storage snapshot can be useful preservation evidence,
but this documentation does not certify it as a complete restore procedure.
Keep the original untouched while investigating a preserved copy. Permission to
open a copy is not permission to manufacture replacement file identities.

## Logical capture and replay

Memory exposes logical capture/replay for model validation and reproducing
operations. Native Shared uses its journal/controller machinery for native
recovery. These are related mechanisms with different operational guarantees.
The native scripting CLI does not yet expose a general logical export/import
or replay-envelope command.

Replay preserves recorded logical identities, captured ancestry and resolved
effects. It cannot recover records absent from its required input, replace a
missing schema UUID with another UUID, or act as an automatic migration system.

## What validation establishes

The archived Shared checkpoint exercised controlled native failures, readiness,
replacement, damaged/truncated targets and later writes. That is evidence of
functional recovery behavior for its captured source. It does not certify every
storage device/controller's behavior under an actual power cut. See
[qualification status](../releases/status.md) and [error outcomes](errors.md).
