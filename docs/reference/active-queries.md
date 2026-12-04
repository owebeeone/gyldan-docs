# Graph queries and watches

Use these APIs with a current GyldanDB alpha development build. The component
guide covers the application-facing contract and examples for this surface.
[Graph queries, watches and active UI examples](https://owebeeone.github.io/gyldan/graph-queries-and-watches/)

| Need | API |
| --- | --- |
| Select records by identity, concept and reference paths | Build a `gyldan_core.graph.Selection` and call `graph.evaluate`. A saved lens can compile into a selection with parameters. |
| Refresh a query at a newer committed version | Keep `graph.evaluate_tracked` state and pass it to `graph.advance`. With just two version coordinates, use `graph.delta`. |
| Subscribe to changes to a selection | Open `Catalog.open_changes`, pair it with a Core reader for the same resolved handle, and iterate `graph.watch_selection`. |
| Refresh a custom projection after commits | Read the change handle directly and evaluate against `reader.at(change.version)` for the exact delivered view. |

On macOS, change handles opened in a forked child use the periodic `interval`
check. A new process started with spawn or exec can use filesystem
notifications.

A UI consumer needs a separate checkpoint for each verified authorization
and visibility scope, database, handle, selection and parameter set. Keep
the applied rows with the complete version. Replace the view on a fresh
snapshot, including an empty one. Apply patches only with matching ordered
ancestry and a forward target. For a forward patch with an unfamiliar base,
recompute from the checkpoint if both versions are available in the same
scope, or request a fresh snapshot.

On authorization or scope loss, hide prior rows and provenance, retire
the subscription and discard its late messages even when the data version
matches. Once the new scope is authorized, start it from its own snapshot.
UI ordering and the server-to-browser protocol belong to the application.

The [Python operator and lifecycle reference](https://owebeeone.github.io/gyldan/python-reference/#graph-selections-and-change-notifications)
covers traversal and projections, result shapes, read timeouts, cancellation
and handle ownership. The [component guide source](https://github.com/owebeeone/gyldan/blob/main/docs/graph-queries-and-watches.md)
is also available from the public repository.
