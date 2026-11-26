# From a command to a committed record

Generated Python objects reach storage through ObjectHandle and Shared Py's
native Core Py provider. Once an operation reaches native Shared, the same
Engine model owns its semantics. The generated-object path is exercised in the
captured provider baseline, including queries, folders, history and reopen.

The existing native CLI and low-level Python scripting handle already follow
the route described below. There is no CLI-only storage format or Python
in-memory substitute behind these commands.

## Open a database

1. Python validates the path, selector and explicit logging options.
2. Shared inventories the native catalog directory and validates the selection.
3. The writable path acquires the required native authority. The read-only path
   respects its different capability rules.
4. Shared establishes a usable journal and working-set state through its normal
   open/recovery controller.
5. The returned Python session owns the native storage and logging control.

Selecting a UUID or journal name still requires a complete inventory. A filename
that looks plausible does not prove identity, lineage, readiness or ownership.
Ambiguous or damaged selections are refused rather than guessed.

## Begin, change and commit

Consider a CLI `add Book --values ...` operation:

1. The CLI parses its JSON input before opening storage for the model operation.
2. The handle starts a transaction and captures its current state and complete
   ancestry view. Later parent commits do not retarget that attempt.
3. Engine validates the proposed instance and values against the visible schema.
4. Pending changes and accepted logical operations remain private to the attempt.
5. Commit prepares the new persistent state and validates its final effects.
6. Shared's journal/publication protocol establishes the durable-before-visible
   ordering required by the native assembly.
7. Publication exposes one consistent state. The CLI prints its own successful
   commit acknowledgment, then closes the session.

The model uses copy-on-write state. The first write needing a new version copies
the affected object or path; later writes can reuse that attempt's private copy.
Previously published views are preserved.

An exception in the body of the Python transaction context attempts rollback.
A commit exception is propagated and must be interpreted by its outcome; it is
not evidence that blindly repeating the operation is safe.

## Read a record

An instance UUID is resolved through the selected transaction view, then its
concept and property definitions provide interpretation of the stored values.
The low-level native scripting API returns owned dictionaries and tagged values.
The generated object model presents typed instances and guarded collections over
the selected provider. Neither application route should expose unowned mapped
pointers to callers.

`NativeHandle.records` captures a committed fixed view before scanning identities
and materializing results. Its `limit` and `offset` control returned records;
they do not turn the scan into an indexed query. General query-expression
bindings and generated-class queries through the native Core Py adapter are
qualified by the later provider baseline. That evidence is distinct from the
earlier dictionary-scan checkpoint; query syntax does not by itself promise
physical index execution.

Engine keeps a process-private read index for each open database. A read of a
committed view first asks that handle's index for the slot, instance row, key
listing or concept listing it needs, and goes to storage only for what the
index does not hold. Schema facts worked out from those reads, such as a
concept's ancestry and its property definitions, are kept once for every view
in the same schema state. A commit appends marks for what it touched, so
nothing is rebuilt after a transaction. The index is never stored and never
changes a result. See [the read index](../operations/read-index.md).

## Replay the logical work

Engine records resolved model operations and the identity/view information needed
to apply them. Replay validates its input and applies the captured effects through
the same model boundary. It does not draw replacement UUIDs, refresh ancestry to
the current parent, or choose a different merge policy.

Core builtin concepts and property definitions have fixed UUIDs. Root creation
is followed by the ordinary recorded bootstrap at root change 1. Replay uses
those recorded operations rather than creating another baseline from the
currently installed manifest.

See [publication and journals](publication-and-journals.md) for the distinction
between logical replay, native framing and diagnostic logging.
