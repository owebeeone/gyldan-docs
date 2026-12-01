# Recovery, preservation and backups

Shared's transaction journal is authoritative input to its native open/recovery
controller. Diagnostic logs are not replay input. A historical model view is not
a standalone backup of the database files.

For a portable copy of a directory, see [Archive a directory with COWAR](cowar.md).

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

When a writable session opens an affected handle with an incompatible root or
numbered-segment header, Shared automatically rebuilds it from its supported
journal. It validates the replay input, makes the candidate durable, and
activates the replacement. A compatible journal keeps its logical changes
and file format throughout this operation.

Changing the journal format is a separate operation. See
[journal upgrades](journal-upgrades.md) for the planned workflow when open
reports that the journal needs upgrading.

An incompatible-format rebuild needs exclusive holds on both regions of
`.gyldan-<database-id>-open.lock` in the `.gyldan` directory. Writable
sessions coordinate on byte 0.
Read-only sessions hold byte 1 shared and never create the file: a
read-only open that finds no lock file returns
`DatabaseRefused("not_trusted")` until a writable open makes it. If
another session blocks either exclusive hold, open returns
`DatabaseRefused("busy")` before changing the journal or working copy.
Close the other session and retry the writable open.
Ordinary same-format recovery uses byte 0 and the usual per-handle locks.
Close earlier alpha clients before the first upgrade to the region protocol.

Read-only open returns the available published state when it can admit it.
An incompatible working copy requires a writable open to rebuild it. Keep
the original refusal and its context when diagnosing an admission failure.
See [recovery diagnostics](logging.md#recovery-diagnostics) for replay and
open-failure logging.

## Rebuild with another layout

`TreeLayout` supplies named B+ and radix sizes to a writable open. Pass
`default_tree_layout` for every handle that needs a fresh journal rebuild.
Use `replay_tree_layouts` to override that default for particular handle UUIDs.

```python
from gyldan_shared import Catalog, TreeLayout

layout = TreeLayout(bplus_node_size=5, radix_node_size=732)
with Catalog("./data").open(name="library", default_tree_layout=layout) as database:
    print(database.get_handle("main").get_version())
```

For a known child UUID, pass
`replay_tree_layouts={child_id: TreeLayout(bplus_node_size=3, radix_node_size=2)}`
along with the common default. The override wins for that child. Without either
option, a full rebuild uses a readable predecessor's layout or the built-in
sizes, 14 and 32. Ordinary reopen, journal catch-up and activation of an already
prepared working copy keep the existing root layout. Supplying a layout alone
leaves a healthy working copy in service.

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
  A copy that drops `.gyldan-<database-id>-open.lock`, such as a glob copy of
  the directory's contents or a tool that excludes `*.lock`, refuses read-only
  opens as `not_trusted` until one writable open recreates the file.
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
