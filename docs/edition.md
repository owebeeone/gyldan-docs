# Documentation edition

This is the **development edition**, assembled on 18 November 2026. It is not a
promise that every component at a common alpha tag has the same qualification.

The [source manifest](reference/sources.md) records the exact committed member
revisions used for API signatures, bundled owner documents and the dependency
map. Narrative pages explain those interfaces and cite qualification boundaries.
The [Python migration guide](tutorials/schema-migrations.md) and
[API reference](reference/migrations.md) cite their separate, later alpha
checkpoint. The [bytes tutorial](tutorials/bytes-queries.md) uses a later
bytes-capable native alpha build. The bundled snapshots for generated
references retain their original provenance.

## Reading validation claims

- Engine/Memory's working checkpoint records 1,360 passing CTest cases over
  24 configurations and 13 profiles.
- Shared's archived E checkpoint records 1,104 cases over 24 configurations;
  its companion provider matrix records 5,918 cases. Later logging integration
  is outside those particular archives.
- Shared Py's native Core Py adapter baseline completed 15 GCI aliases and
  30 Debug/Release configurations: 2,024 passes, 16 expected Windows
  fresh-creation skips, and no failures/errors. These cover 11 distinct
  OS/compiler/filesystem combinations. Paired Windows aliases are separate
  executions; macOS x86 runs through Rosetta. The exact source snapshots and
  qualification boundaries are recorded in [status](releases/status.md).
- The baseline's Windows skips do not qualify the newer local-NTFS directory
  creation fix. That change has separate owner-reported local acceptance and
  an independent platform rerun. Strict creation refuses ReFS and unqualified
  routes by default; local ReFS can opt in to best-effort creation
  ([Windows ReFS](operations/windows-refs.md)).

The adapter owner supplied the final matrix completion and confirmed that the
committed Shared Py runtime in this edition is byte-identical to the qualified
runtime. The bundled committed validation document predates that final addendum;
its earlier in-progress wording is retained as source evidence. This distinction
does not turn later dependency changes into qualified baseline inputs.

For exact evidence and later updates, follow the owner records in the source
inventory and [feature status](releases/status.md). A documentation build checks
the bundled source, generated reference and site links; it does not silently run
the native database's full platform matrix.

## Versioned publishing

The initial site publishes this development edition at its root. A future stable
edition should identify a coordinated release and retain its own manifest and
tested examples. Do not relabel a development build as a stable release merely
because the site itself builds successfully.
