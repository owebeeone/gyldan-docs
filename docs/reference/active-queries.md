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

A UI consumer needs a separate checkpoint for each authorized database,
handle, selection and parameter set. Keep the applied rows with the complete
version. Replace the view on a fresh snapshot, including an empty one. For a
patch with an unfamiliar base, compute a delta from your checkpoint if both
versions are available in the same scope, or request a fresh snapshot.
Restart the subscription when scope changes and discard late messages from
the previous scope. UI ordering and the server-to-browser protocol belong to
the application.

The [Python operator and lifecycle reference](https://owebeeone.github.io/gyldan/python-reference/#graph-selections-and-change-notifications)
covers traversal and projections, result shapes, read timeouts, cancellation
and handle ownership. The [component guide source](https://github.com/owebeeone/gyldan/blob/main/docs/graph-queries-and-watches.md)
is also available from the public repository.
