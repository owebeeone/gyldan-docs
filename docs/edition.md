# Documentation edition

This is the **development edition**, assembled on 18 November 2026. It is not a
promise that every component at a common alpha tag has the same qualification.

The [source manifest](reference/sources.md) records the exact committed member
revisions used for API signatures, bundled owner documents and the dependency
map. Narrative pages explain those interfaces and cite qualification boundaries.
Uncommitted or newer code is outside that provenance until an explicit refresh.

## Reading validation claims

- Engine/Memory's working checkpoint records 1,360 passing CTest cases over
  24 configurations and 13 profiles.
- Shared's archived E checkpoint records 1,104 cases over 24 configurations;
  its companion provider matrix records 5,918 cases. Later logging integration
  is outside those particular archives.
- The native Python model/CLI expansion has local installed-wheel evidence:
  Windows Debug 25 passes plus its expected creation-capability skip, WSL GCC
  Debug 26 passes, and an MSVC Release extension build. Those local results do
  not replace the earlier catalog/logging-only seven-profile GCI qualification.

For exact evidence and later updates, follow the owner records in the source
inventory and [feature status](releases/status.md). A documentation build checks
the bundled source, generated reference and site links; it does not silently run
the native database's full platform matrix.

## Versioned publishing

The initial site publishes this development edition at its root. A future stable
edition should identify a coordinated release and retain its own manifest and
tested examples. Do not relabel a development build as a stable release merely
because the site itself builds successfully.
