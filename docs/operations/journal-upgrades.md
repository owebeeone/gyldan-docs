# Upgrade a catalog's journals

Gyldan 0.1.0rc1 uses logical record encoding 5. Use the instructions
and journal upgrade tool from the target build.

## When open says an upgrade is required

The catalog contains journals in a format the installed Gyldan version knows how
to upgrade. A normal open stops before changing the catalog. The error identifies
the older format and points to the separate journal-upgrade tool. A damaged
journal or an unknown format has a different error.

1. Retain the original catalog and stop its writers so the converter can read a
   consistent set of journals.
2. Run `gyldan-journal-upgrade` from the target release. Pass the old catalog
   directory containing `.gyldan` and a new destination directory. By default,
   the tool includes every database in that directory, including databases
   whose journals already use the target format. Use `--database NAME` to
   upgrade a single database explicitly.
3. Add `--rebuild-segments` to prepare every handle in every included database
   for read-only access. Without the flag, the target Gyldan release builds
   segment files on writable access.
4. Check the new catalog before switching your application to it. The original
   is still available for inspection with a compatible older release.

```sh
gyldan-journal-upgrade ./old-data ./upgraded-data --rebuild-segments
```

For a complete offline journal copy with no database lock files, add
`--offline-copy`. Use this option only for a stable copy that no process
will open or modify during the upgrade.

The upgrader flushes the journal files and attempts to sync the destination
directories. If the filesystem cannot sync directories, as can happen on
Windows ReFS, the upgrader publishes the copy on a best-effort basis. Keep the
source catalog until you verify the destination.

If you convert without `--rebuild-segments`, open each database writable
and visit its handles to prepare them later. Use the same recovery step
if conversion succeeded but rebuilding failed. For a database named `library`:

```python
from gyldan_shared import Catalog

with Catalog("./upgraded-data").open(name="library") as database:
    for handle in database.get_handle().iterator():
        print(handle.get_id())
```

| Source framing | Source records | 0.1.0rc1 |
| --- | --- | --- |
| 1 | 1 | Convert to framing 1, records 5. |
| 1 | 2 | Convert to framing 1, records 5. |
| 1 | 3 | Convert to framing 1, records 5. |
| 1 | 4 | Convert to framing 1, records 5. |
| 1 | 5 | Open directly. A directory-wide upgrade also carries these journals into the destination. |

A journal upgrade carries recorded values and history to the new format. List
positions are preserved. For old maps without recorded positions, the converter
seeds positions in the order it first sees each key when scanning journals in
handle ID order. New map writes follow the current insertion-order rules.

With a current-format journal, an outdated segment file can usually be rebuilt
by a normal writable open. See [recovery](recovery-and-backups.md#normal-reopening).

## Historical views and merges

An old single-parent version becomes a graph with one link at each step. Its
handle IDs, change numbers and overlay or copy-on-write modes remain available.
The converted journal keeps each merge's original source and destination.
A converted merge supplies no source ordering evidence, so an ancestor write
that the original reader masked stays masked in that fixed view. A new child
over converted history observes the same rule for those merges. A merge you
publish after conversion uses its source capture for ordering. It can change
a subsequent live result while an earlier exact version still reads as before.

Migration schema, binding and applied receipt records use v2 capture text.
Their original topology, scan and assessment digests are preserved. To inspect
existing live schema conflicts after rebuilding the segments, run the
read-only structural audit. The report identifies its scope and the captures
it could check. Missing receiver evidence makes that scope incomplete.

```sh
gyldan-shared --catalog ./upgraded-data --database library audit-structure
```

## Choose the storage layout

Use `--segment-size` to set the segment capacity in bytes, in multiples of
64 KiB. Use `--bplus-node-size` and `--radix-node-size` to set the respective
tree node capacities. If omitted, they use the normal defaults of 4 MiB,
14 keys per B+ node, and width 32 per radix node.

```sh
gyldan-journal-upgrade ./old-data ./upgraded-data --rebuild-segments \
  --segment-size 8388608 --bplus-node-size 24 --radix-node-size 64
```

These options configure the temporary store used for conversion and the
segments created by `--rebuild-segments`. If you rebuild later instead, pass
`segment_size` and `default_tree_layout` to the first writable Python open.

## When a commit exceeds the decode limit

The default limit is 500,000 encoded items per journal document. If the upgrade
reports this limit, the source is unchanged and the destination has not been
published. Retry with a higher limit:

```sh
gyldan-journal-upgrade ./old-data ./upgraded-data --max-decode-items 750000 --rebuild-segments
```

The rebuild option uses the same limit. For later recovery, pass the same
`--max-decode-items` value to `gyldan-shared`, or pass `max_decode_items` to
`Catalog.open` in Python. A higher item limit allows the decoder to use more
memory. The limit applies separately from the journal's byte and nesting limits.
