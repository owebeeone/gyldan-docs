# gyldan-core: requirements

Status: 17 November 2026. Requirements, with proposed interfaces. A signature
marked *proposed* is a starting point, not a decision.

## Purpose

gyldan-core states what a gyldan database is, apart from how any one is
built: the model, the interface every database offers, the values it holds,
the errors it raises, the records that go into its journal, and the tests any
implementation must pass.

Two databases implement it: one with nothing on disk and one on files shared
between processes. A caller written against this repository works with
either.

## Where it sits

- **Uses:** [gyldan-bigint](../../gyldan-bigint/dev-docs/REQUIREMENTS.md) and
  [gyldan-base](../../gyldan-base/dev-docs/REQUIREMENTS.md), and
  [gyldan-query](../../gyldan-query/dev-docs/REQUIREMENTS.md); and, from
  outside gyldan, `taut`, for the schema of its records (CORE-75).
- **Used by:** gyldan-engine, gyldan-memory, gyldan-shared and gyldan-python.
  See [the repository map](../../dev-docs/repo-map.md).
- **Meaning of conditions:**
  [gyldan-query](../../gyldan-query/dev-docs/REQUIREMENTS.md) defines what a
  condition means (QRY-10 to QRY-15) and owns its condition tree, operators,
  tests, looks and bounds. Core directly uses and may re-export those types;
  it defines no second condition tree. Query does not depend on core.
- **Rules for the code:**
  [C++ coding standards](../../dev-docs/CPP_CODING_STANDARDS.md).

## The model

- **Instances.** Everything stored is an instance, named by a UUID that never
  changes.
- **Concepts.** Every instance belongs to a concept. A concept is itself an
  instance, of the built-in concept named `concept`, which is an instance of
  itself. A concept may extend any number of other concepts, and then has
  their properties, and those of every concept they extend, as well as its
  own.
- **Properties.** A concept defines properties. Each definition is an
  instance of the built-in concept `property`, with a name, a type, whether a
  value is required, and an optional default. A concept's name, its
  definitions and the concepts it extends are ordinary properties of the
  concept.
- **Values.** A property of an instance holds a value: text, a number (a
  64-bit integer or a float), an integer of any size, a boolean, an explicit
  null, or a reference to another instance. A reference may be null. An
  explicit null is different from having no value, and from a null
  reference.
- **Keyed properties.** A property can hold many entries, each named by a
  key: a position, an integer of any size, text, a boolean or a float. A
  single-valued property is the entry with no key. A list is a property
  keyed by position.
- **Changes.** Every commit is a change with a number. Nothing is ever
  overwritten: the value a property had at any earlier change can still be
  read. Each handle numbers its own changes, and its numbers rise. The
  numbers of two handles are unrelated: change 7 of a child and change 7 of
  its parent have nothing to do with each other.
- **Handles.** Each handle owns one local publication stream. A child has ordered direct
  links with an overlay or copy-on-write mode on each link. The first link identifies
  the owner. Fixed handles provide read-only access.
- **Versions.** Each transaction, query or fixed handle captures an ordered
  graph of local publications and their parent views. The graph is its version.
- **Transactions.** Writes happen in a transaction on a handle. One
  transaction is open at a time on a handle. Several handles of one database
  can each have a transaction open at once.
- **Store properties.** A handle also holds properties that belong to the
  store itself and to no instance. Each handle has its own.

## Requirements

### The interface

- **CORE-1.** The database's interface is abstract. A caller holds a storage
  and handles through it and cannot tell which implementation is behind it.
- **CORE-2.** It names no idea of storage: no segment, generation, file or
  journal.
- **CORE-3.** Instances are named by UUID and properties by name, in every
  call.
- **CORE-4.** Every read made through one fixed handle sees one state of the
  database, that of the handle's version (CORE-131), however many calls it
  takes and whatever is committed meanwhile.
- **CORE-5.** A handle that is not fixed and has no transaction open reads
  the newest committed state at each call. A caller that needs several reads
  to agree fixes the handle first, and the interface makes that one call.
- **CORE-6.** Asking for a value that is not there has a form that returns
  "no value" as a result and raises nothing. Raising is for faults.
- **CORE-9.** The read that returns "no value" does so only for an instance
  the handle can see. For an instance it cannot see, because the instance is
  unknown or was not yet created in the state the handle reads, it raises a
  key error.
- **CORE-7.** A value can be read together with its definition's `required`
  and `default` in one call and one state. The same call says whether the
  instance's concept has the property at all.
- **CORE-8.** A read and a condition see the stored value only. A
  definition's `required` and `default` are reported to the caller (CORE-7)
  and never applied by the database: a default is never returned in place of
  a value that is not there, and a required property with no value refuses
  neither a write nor a commit.
- **CORE-19.** A read names one property of one instance. The interface has
  no call that gives an instance with its properties gathered, and an
  implementation keeps none gathered: gathering and caching belong to a layer
  above.
- **CORE-139.** A storage opened before a `fork` is unusable in the child
  process. Every call there on the storage, on a handle of it or on a
  transaction of it is refused with a state error whose named reason says
  so, the same whichever implementation is behind it.

### Transactions and changes

- **CORE-10.** Starting a transaction takes the handle's writer's lock until
  the transaction ends. If another writer holds it, the start is refused at
  once with a named error.
- **CORE-14.** One transaction is open at a time on a handle. Transactions on
  different handles of one database can be open together, and each commits on
  its own.
- **CORE-15.** A read through a handle with a transaction open returns what
  that transaction wrote, removed or created. For everything else it returns
  the state of the version the transaction took when it started (CORE-131),
  whatever is committed in a parent meanwhile, for an overlay too.
- **CORE-16.** A write with no transaction open, a commit or a rollback with
  none, and a start on a handle that already has one are each refused with a
  state error.
- **CORE-11.** A commit returns the new change number, a number of the
  handle's own layer (CORE-130). A transaction that changed nothing commits
  to the number the handle already had (CORE-78).
- **CORE-12.** A rollback leaves the database as if the transaction had not
  started.
- **CORE-13.** After a commit I/O failure or an unknown commit outcome, the
  storage session permanently refuses further changes. Recovery uses a fresh
  session; existing objects follow the stale-read contract of CORE-143.
  A proven noncommitted staging append failure follows CORE-149 instead.
- **CORE-140.** A transaction is on one handle and is recorded by that
  handle's journal where records are kept. It is the same transaction, with
  the UUID assigned when it starts (CORE-74). An error reporting an unknown
  commit outcome carries that transaction UUID and the UUID of its owning
  handle. Neither a proposed change number nor the parent's change number
  identifies this attempt.
- **CORE-141.** After reopening the same database instance, a caller can
  ask for a transaction's outcome by handle UUID and transaction UUID. The
  result is one of three named states: committed, not committed, or unknown.
  A committed result gives its change number in that handle's own layer
  when the recorded operation has one; unnumbered operations of CORE-65
  have none. A not-committed result requires sufficient evidence. A partial
  scan, damaged or unavailable evidence, or a transaction still in progress
  cannot establish non-commit. Provider I/O errors retain their normal
  error reporting. The lookup changes no data, does not retry the operation
  and never searches another database instance for matching UUIDs. A
  no-change transaction ends as a rollback (CORE-78), so its journal outcome
  is not committed despite the successful no-change API return.
- **CORE-142.** Retrying after a confirmed non-commit starts a new
  transaction with a new UUID. The unsuccessful attempt consumes no change
  number. If no intervening numbered change consumes it on that handle, a retry that
  makes a change takes the same next change number the first attempt would
  have taken. Parent and child handles number their changes independently.
  An I/O error alone does not establish non-commit or justify assuming that
  this number is still available.
- **CORE-143.** A commit I/O failure or unknown commit outcome leaves existing
  handles and concept instances stale, readable and nonwritable. This is a
  C++ model guarantee, preserved by the Python bindings and object API.
  Retained reads include pending creations, values and removals over the
  captured base view, including properties, collections, references and
  schema that the caller has not read before. Other existing views keep their
  captured state. These reads neither claim that pending edits committed nor
  refresh to later database state. Retention must survive recovery and later
  allocation in a fresh session; it cannot depend solely on a wrapper cache
  or abandoned storage that may be reused.
  Through the stale session or its handles, opening another handle or fixed
  view, reopening in place, starting or completing a transaction, and changing
  any instance or schema are refused with a named state error, proposed reason
  `stale_after_io_failure`. No rollback or failure cleanup discards the
  retained object state. Required writer cleanup releases writable
  capabilities while retaining read ownership, so keeping old objects alive
  does not block a fresh session's recovery. A fresh open never revives or
  silently rebinds old objects. Explicit close, destruction and fork rules
  retain their separate meanings. Ordinary validation, build or non-I/O
  commit refusals keep their existing rollback rules; a read I/O error alone
  does not invoke this transition.
- **CORE-149.** An I/O failure while staging a record, when the provider can
  establish that the attempt has not committed and can never commit (JRN-81),
  rolls back that transaction's entire pending state to its pinned start view.
  This includes earlier accepted edits, removals, creations, collections,
  references and schema, not just the call that failed. Existing live concept
  instances and wrappers immediately read that start view; wrapper caches and
  collection proxies must not retain tentative edits. Instances created only
  by the failed transaction become nonexistent. Already captured immutable
  views and cursors keep their capture contracts.
  The original I/O failure is raised at the staging call and latched on the
  failed transaction. It accepts no further mutations. The next explicit
  commit or rollback reports that failure even if the caller caught it earlier,
  ends the failed transaction and consumes the latched end notification.
  Until that end call, `in_transaction` reports open and a second begin is
  refused under CORE-16. Session/process/fork guards still apply first.
  For an API-managed lifecycle or merge attempt, the failing operation is
  itself the end call: it reports the failure and leaves no phantom open
  transaction requiring a caller commit/rollback.
  After the failed transaction ends, a new transaction may use the same open
  storage session, handle and existing instances; no caller shutdown, close,
  reopen or object reconstruction is required. The provider internally
  replaces/reopens the stopped journal writer under normal admission and
  recovery rules before accepting new work. Recovery errors remain errors;
  the stopped writer itself is never reused. The retry has a fresh transaction
  UUID and consumes a change number only on a changing commit (CORE-142).
  Other handles' independent transactions retain CORE-14's guarantees.
  The failure phase and established noncommit must be distinguishable without
  parsing error text, including by bindings that invalidate wrapper state.
  This rule never treats an unknown commit outcome as a proven rollback.
- **CORE-17.** A change number crosses to and from an unsigned 64-bit integer
  through one named function, for the record encoding and for bindings to
  other languages. Nothing else makes a change number from an integer.
- **CORE-18.** A change asked of a database that was opened to read only is
  refused with a state error whose named reason says so. This covers
  starting a transaction, making or closing a handle and a merge, and the
  refusal comes before any lock is taken.

### Change numbers and versions

- **CORE-130.** Each handle numbers its own changes, in the order they
  commit, independently of every other handle. Numbers of different handles
  are unrelated and do not compare: change 7 of a child and change 7 of its
  parent have nothing to do with each other.
- **CORE-131.** Each transaction, query and fixed handle retains its full rooted
  graph of captured subviews. A node identifies one local publication and its ordered
  parent edges. Equivalent subviews share a node. A handle can occur at several
  revisions, or at the same revision with different ancestry.
- **CORE-132.** Each published change records the exact graph observed at its
  transaction start. Each merge records both its destination base and source graph.
- **CORE-133.** Opening an integer fixes the receiver at its local publication
  and restores the ancestry it observed. Before its first change, a child reads its
  parents' creation captures. Opening a full version restores its exact graph.
- **CORE-134.** A receiver-local write or tombstone wins. For an inherited
  property slot, consider each source's latest eligible write across all captured
  occurrences. Discard causally superseded writes as a set. Among surviving writes,
  choose the earliest admitting occurrence in depth-first link order. A winning
  tombstone gives absence. Keyed enumeration and query matching use the same rule.
- **CORE-135.** Transactions pin the starting graph. Fresh live captures follow
  each overlay link and reuse the full creation capture on each COW link.
  Published history bounds apply independently to each occurrence.
- **CORE-136.** A merge publishes one change on the selected direct parent. A
  multi-link child requires an explicit destination. The destination base defines
  visibility before the merge. Normal merges observe the source graph for causal
  ordering. Converted legacy merges retain it as a replay dependency only.
- **CORE-137.** Equality and hashing use the canonical TAUT capture graph.
  Nodes appear once in depth-first link-order postorder. Links carry a mode and
  an earlier target index. The last node is the root. `layers()` derives
  first-encounter precedence. `ancestor(id)` or a direct-link ID path selects
  a subview. Ambiguous IDs report candidate paths and changes.
- **CORE-138.** A change is named by its handle's UUID and its number in
  that handle's layer. The history calls (CORE-30) give changes so named.

### Handles

- **CORE-20.** A storage gives a root handle by name.
- **CORE-24.** A database has exactly one root handle. The first call that
  asks a new database for its root names it. Asking for a root by any other
  name is refused with a key error.
- **CORE-21.** A handle creates a child with ordered parent links. Only the
  first parent owns and lists it, in creation order. Creation checks prospective
  live structural bindings and reports `migration_conflict` before recording an
  incompatible birth. A busy admission lease identifies the unit in `WriterBusy`. Creating a
  child through a parent with an open transaction is refused with
  `StateError(StateFault::transaction_open)`, in either child mode, before
  drawing UUIDs, starting a journal attempt, creating provider resources or
  changing storage. The refusal creates no child and changes neither the
  parent's pending edits nor its transaction state. After the transaction
  ends, normal child creation remains an unnumbered lifecycle operation
  under CORE-65.
- **CORE-25.** Each handle has a UUID, given when it is made, that stays the
  same when the database is opened again. Records name a handle by it
  (CORE-67).
- **CORE-144.** A logical database has one stored UUID, shared by all its
  handles and files. It identifies neither a directory nor one runtime open
  (CORE-28). A handle has its own UUID; the root handle may use the logical
  database UUID. Each handle's direct ancestry is a list of parent handle
  UUIDs fixed when it is created. The root has no parents. A child has
  one or more distinct parents in semantic order, all in the same logical
  database. Each direct edge has an immutable mode. Creation and replay check
  parent membership, order and acyclicity before exposing the handle. CORE-131
  and CORE-132 record each occurrence's complete capture.
- **CORE-145.** A handle state being rebuilt is not available for a new
  current-state read or transaction until rebuilding has established its
  final handle-local change and published a complete state. The backend
  reports unavailability by name, without exposing partial replay state.
  A read that captured a complete immutable view before rebuilding began
  may finish using that view. Existing retained stale snapshots of CORE-143
  keep their read-only guarantee; they do not represent current rebuilding
  state. Backends own rebuild coordination and error details.
- **CORE-29.** A handle also has a label a person can read. The root's label
  is its name. A child's is its parent's label, a dot, and the child's place
  among its parent's children counted from 1, as in `main.1.2`. A label
  depends on the order of creation and identifies nothing in a record.
- **CORE-26.** A child reads each property it has not itself written from its
  parent: an overlay as the parent is now, a copy-on-write child as the
  parent was when the child was made. It does so one property at a time: a
  child that wrote one property of an instance still reads that instance's
  other properties from its parent. What the child wrote wins over any later
  write in the parent. Which instances a child sees follows the same rule,
  and an instance created in a child is not seen by its parent.
- **CORE-28.** Two handles compare equal exactly when they are the same
  handle of the same database and are fixed at the same version or both not
  fixed. A handle says which database it belongs to, so a caller can tell
  whether two handles share one. This refers to the runtime database
  instance, not merely matching persisted database UUIDs: an externally
  copied folder retains its UUIDs but is a separate database instance.
  The runtime identity may be ephemeral; its representation and lifetime
  remain to be specified. The proposed `database()` result must support this
  distinction without requiring stored UUIDs to change.
- **CORE-23.** Closing a handle stops writes through it. Reads stay valid.
- **CORE-27.** Closing a handle with a transaction open is refused with a
  state error. A closed handle refuses a new transaction, a new child, and a
  merge from it or into it, each with a state error.

### Merges

- **CORE-22.** A child's values are copied to its parent by a merge: either
  everything the child wrote and created, or the named properties only. A
  merge is one new change in the parent (CORE-136).
- **CORE-100.** For each selected property a merge copies the value the child
  reads now, whether the child wrote it or only reads it through from its
  parent. So a copy-on-write child's older view of a named property replaces
  a later value in the parent.
- **CORE-101.** A merge skips a selected effect when its final value and
  effective map placement agree with the receiver. A stable map binding copies
  the selected source's durable position and repeat recipe when applicable.
  If no effect differs, the merge makes no change and returns the
  number of the parent's latest change.
- **CORE-102.** A merge of everything selects every property the child itself
  has written, including map moves with equal values, and every instance it has
  created. A merge leaves the child
  unchanged.
- **CORE-103.** A merge carries removals: a selected property with no value
  in the child and a value in the parent is removed in the parent. The
  parent's history keeps the old value and map placement in the old capture.
- **CORE-104.** A merge creates in the parent each instance the parent cannot
  see and needs in order to read what was merged: the instance that owns a
  merged value, its concept, that concept's property definitions, and any
  instance a copied reference names. It creates no other instance.
- **CORE-105.** Of an instance created because it owns a merged value, only
  the selected properties are copied. A concept, a definition or a referenced
  instance created because it is needed is copied whole: every property of it
  that the child wrote. A selected property with no value in the child
  creates nothing.
- **CORE-106.** A merge overwrites the parent's value with the child's even
  when the parent changed that value after the child was made. It reports no
  conflict.
- **CORE-107.** A merge is refused with a state error on a root handle, on a
  fixed handle, when the child or its parent is closed, and while either has
  a transaction open. It is refused with a key error for a selected property
  of an instance the child cannot see, and with a value error for an empty
  property name. A refused merge changes nothing.
- **CORE-108.** A merge goes to the child's own parent and no further.
- **CORE-109.** Instances a merge creates in the parent take their place in
  the order in which they were first created, not the order in which their
  handles committed them. The order is the same after the database is opened
  again. Open decision 10 says what this costs.

### History

- **CORE-30.** A handle gives: the version it reads at; itself fixed at a
  version or at one of its own changes; the last change that touched an
  instance; the change before a given one that touched it; and the changes
  that touched any of a set of properties.
- **CORE-31.** Fixing a handle at a change its layer does not have is
  refused with a key error. So is fixing it at a version that does not name
  exactly the handle and each handle from it to the root, or that names for a
  layer a change that layer does not have. Whether any other version is
  refused is open decision 11. A fixed handle can itself be fixed at any
  change of its own layer at or before the one in its version; a later one
  is refused with a key error.
- **CORE-32.** A fixed handle refuses every write, transaction and merge with
  a state error. It never sees an open transaction, and it can be obtained
  while a transaction is open on the handle.
- **CORE-33.** An instance is not visible in a state before its creation: a
  read of it through a handle fixed there raises a key error.
- **CORE-34.** The history calls answer for the changes the handle can see:
  its own, and those it reads through from its parents. They include the
  change that created the instance and any merge into the handle. On a fixed
  handle they answer as of the version it is fixed at. Each change is named
  as CORE-138 says.
- **CORE-35.** The last change of an instance that a merge created in the
  parent is the merge. Asking for the last change of an instance created in
  a transaction that is still open is refused with a key error.
- **CORE-36.** The changes that touched a set of properties are given each
  once, those of one layer in rising order. A write that changed nothing is
  not among them. They are oldest first under the recorded-visibility order
  of CORE-148, without comparing raw numbers from different layers.
- **CORE-37.** Where the changes that touched an instance lie in more than
  one layer, which is last and which precedes a given one follow that same
  effective recorded-visibility history (CORE-148).
- **CORE-147.** `previous_transaction` and `next_transaction` navigate only
  numbered committed transactions of the receiver's own handle, within its
  captured view. Their change-number boundary is exclusive, their result is
  layer-qualified, and reaching an end returns no result. They do not turn
  an ancestor's number into a transaction of the receiver. Rolled-back and
  no-change attempts are not committed numbered transactions.
- **CORE-148.** `instance_history` and `property_history` capture one committed
  view and return owned, navigable item-history cursors, initially at the
  newest entry. Previous moves toward creation and next toward the captured
  present; a boundary returns false without changing position. An empty
  committed item history has no current entry. Pending edits, rollbacks,
  ineffective writes and parent writes hidden by an override are excluded.
  Entries retain a source `LayerChange` and an immutable readable instance
  snapshot through the selected handle's effective view. Recorded ancestry
  places visible parent changes between local changes; reconstruction uses
  intervening transaction views even when they did not touch the selected
  item. Overlays include later visible parent changes, while copy-on-write
  children retain their creation-time ancestor cutoffs. Applicable local
  overrides remain present in snapshots at an ancestor-sourced entry. This
  is visibility chronology, not a global timestamp order.
  A retained entry owns its snapshot and guard independently of cursor
  lifetime. The snapshot can represent an ancestor's state before the child
  existed without fabricating `Handle.at` or a reopenable child Version.
  It provides instance/concept identity and single-property value, key and
  definition/default metadata reads, never a gathered instance. Session-close,
  fork and retained stale-read rules continue to apply.

### Queries

- **CORE-40.** A handle gives every instance of a concept, each once,
  including instances of concepts that extend it and instances the open
  transaction created.
- **CORE-121.** A listing through a handle with a transaction open yields the
  instances that transaction created after the committed ones.
- **CORE-41.** A handle finds the instances of a concept for which a
  condition holds. The condition is the gyldan-query-owned tree, reused
  directly through the core interface, of all-of, any-of and negation over
  leaves. A leaf names a property, says which of its values it looks at (the
  single value, any entry, or one entry), and applies one test: equals, one
  of several, in a range, or exists. What a condition means is defined by
  [gyldan-query](../../gyldan-query/dev-docs/REQUIREMENTS.md) (QRY-10 to QRY-15).
- **CORE-42.** A query reads through the handle as any other read does. It
  is a view, with a version of its own (CORE-131).
- **CORE-122.** A listing and a query yield results carrying each instance's
  UUID and actual concept identity, with the metadata of CORE-146 sufficient
  to construct concept instances from the results. Properties are read
  through the owning handle; a result does not eagerly gather every property
  of an instance. A condition is a typed value. Explicit ordering is a
  separate option on `find`, as an ordered list of keyless property names,
  directions and missing-value placements. An empty order uses the ordinary
  listing order.
- **CORE-146.** Query execution belongs to the database provider. A cursor
  supplies all identity and concept/schema metadata needed to materialize
  each result as an instance of its actual concept, including derived
  concepts, without follow-up concept or schema lookups. Metadata is owned
  with the result/cursor and may be deduplicated among results. It names the
  captured query view and the view of each schema descriptor; these are not
  assumed identical. A consumer whose class rules use a transaction's
  starting committed schema receives that schema view as well, while query
  matching sees the captured pending changes. If a matching instance's
  concept is absent from the permitted class-schema view, the result states
  that fact so the consumer can give its required materialization error
  without hiding the match or performing another lookup. Results provide
  logical metadata, never generated Python code. They preserve the caller's
  object/handle identity policy rather than requiring a new public handle
  or rebinding an existing object on each query. The provider performs all
  matching and ordering. For explicit order, the provider validates the sort
  fields on the queried concept and its visible derived concepts before
  yielding results. It uses raw scalar values in the captured query view,
  classifies absent, null and NaN together for the requested missing
  placement, and breaks all ties by ascending UUID.
- **CORE-43.** Moved to
  [gyldan-query](../../gyldan-query/dev-docs/REQUIREMENTS.md) as QRY-10:
  numbers compare by value.
- **CORE-44.** Moved to
  [gyldan-query](../../gyldan-query/dev-docs/REQUIREMENTS.md) as QRY-11:
  no value, negation and defaults.
- **CORE-45.** Moved to
  [gyldan-query](../../gyldan-query/dev-docs/REQUIREMENTS.md) as QRY-12:
  empty all-of and any-of.
- **CORE-46.** Moved to
  [gyldan-query](../../gyldan-query/dev-docs/REQUIREMENTS.md) as QRY-13:
  ranges.
- **CORE-47.** A query is refused as a whole with a value error, before any
  instance is read, if any leaf anywhere in the tree names a property the
  queried concept neither defines nor inherits, gives a value the property's
  type does not allow, asks for a range on a reference, or gives a null as a
  bound.
- **CORE-49.** Making a look at one entry with no key is refused with a value
  error.
- **CORE-48.** A cursor yields the instances that matched in the state the
  handle saw when the query was made, whatever is committed while it is
  read.
- **CORE-120.** The shared gyldan-query condition tree can be read by an
  implementation without translation to a second AST: each
  node's kind and parts, and each leaf's property, look, key, test, values
  and bounds.

### Values, keys and errors

- **CORE-50.** The value and key types are defined here, once. An integer and
  a float are different values even when numerically equal, and so are a key
  that is a position and a key that is a boolean.
- **CORE-55.** Two stored values are equal only if both type and content
  match. So an integer of any size is not a number even when it fits 64
  bits, a boolean is not a number, and a null and a null reference differ.
  This decides whether the typed value changed at commit. Map placement is
  compared independently. A value whose content does not agree with its type, or whose
  type is unknown, cannot be made.
- **CORE-51.** An integer key has one form whatever its size.
- **CORE-52.** A float key of negative zero is the key zero. NaN is not a key.
- **CORE-54.** Keys order as: no key, then booleans with false first, then
  integers by value whatever their size, then floats, then text by code
  point. The keys of a property are listed in that order and include only the
  entries that have a value in the state read.
  Ordered map entries are a separate projection over the same tagged keys
  and winning slots. Positions compare positive 64-bit ranks and then the UUID
  bytes of the allocating handle. An ordinary insertion or move appends in
  its captured layer view. Concurrent independent layers compose according to
  this comparison and the existing visibility precedence.
- **CORE-56.** A key tells a caller which kind it is and gives its content. A
  position and an integer of any size are one kind. An integer key that does
  not fit 64 bits is given as an integer of any size.
- **CORE-57.** A list is a property keyed by position, with no stored length.
  Shortening it is one removal for each dropped position, made by the caller.
  History follows the position, not the item.
- **CORE-58.** A property's name is not empty. A call that names a property
  by an empty name is refused with a value error.
- **CORE-59.** Removing a value that the handle does not see is refused with
  a key error. A removal is a change like any other: the value is gone for
  later reads, in the same transaction too, and can still be read at earlier
  changes.
- **CORE-53.** Errors are of three kinds, each with a named reason: something
  asked for is not there; a value given is not acceptable; the call is not
  allowed in the present state.

### Concepts and definitions

- **CORE-80.** A concept can extend any number of concepts. Extension is
  transitive: a concept has the properties of every concept it extends,
  directly or through others, as well as its own.
- **CORE-81.** A concept gains a parent by a write of one entry of its
  `extends` property. The entry's key is the parent's UUID as text and its
  value is a reference to that parent, which must be a concept. A different
  key, a null reference or a target that is not a concept is refused with a
  value error. Removing the entry removes the parent.
- **CORE-82.** A write that would make a concept extend itself, directly or
  through other concepts, is refused with a value error.
- **CORE-85.** A concept gains or loses a property by a write or a removal of
  one entry of its `properties` property. The entry's key is the property's
  name and its value is a reference to the definition. Two concepts share a
  definition by referring to the same instance. A write finds a property's
  definition by that key.
- **CORE-83.** Within the properties a concept has, its own and inherited,
  each name refers to one definition. A write to `extends` or to `properties`
  of a concept, or of any concept it extends, that would bring two different
  definitions under one name is refused with a value error. Two concepts that
  share one definition may both be parents.
- **CORE-84.** Which concepts a concept extends, and which properties it
  therefore has, are read in the state and through the handle of the read,
  like any other value. A handle fixed at an earlier change sees the earlier
  ancestry, and a child handle can add a parent that its own parent does not
  see.
- **CORE-86.** A concept has a name that is not empty and that no other
  concept the handle can see has. A creation or a write that would break
  this is refused with a value error.
  Concept names, property definition names and the keys that attach
  definitions under a property name satisfy the built-in identifier
  validator.
- **CORE-87.** A write to a property definition is refused with a value error
  if it has a key, gives an empty name, gives a `property_type` that is not
  the name of a property type, or would leave the default with a type other
  than the declared one.
- **CORE-98.** A write is checked when the call is made, against the
  definitions the handle sees. It is refused with a value error if the
  instance's concept does not have the property, its own or inherited, or if
  the value's type is not the property's declared type.
  A definition may carry an optional `validator` JSON string. This is
  ordinary unkeyed property metadata and is included in a property
  definition read. A provider refuses assignments that fail an active
  validator and refuses invalid or unsupported rules at installation.
  See the [validator syntax](../../gyldan-validator/dev-docs/VALIDATOR_SYNTAX.md).
- **CORE-88.** A property declared `unknown` accepts a value of any concrete
  type. A definition's default is a value of the type that definition
  declares, so a definition declared `unknown` has no default.
- **CORE-89.** A reference property accepts a null reference. It refuses a
  reference to an instance the handle cannot see. Where the definition names
  a target concept, it accepts an instance of that concept or of any concept
  that extends it.
- **CORE-96.** Reading a value does not depend on the property still being
  defined for the instance's concept. A value stays readable after its
  property is taken from the concept, or after the parent that supplied the
  property is removed, though it can no longer be written.
- **CORE-150.** Preparing and checking a migration use pinned committed
  views without starting a writer. The result binds the proposed definition,
  versions and observed dependencies to the issuing runtime and handle.
  A scan reports explicit completion and eligibility. A cancelled or blocking
  scan cannot authorize publication.
  Python migration proposals default to `require_repair`, which blocks
  publication when an affected stored value fails the proposed validator.
  The deprecated `retain_existing` policy requires an explicit selection and
  can retain unchanged invalid values under the existing retention rules.
  New assignments must pass validation and required conversions must succeed
  under either policy.
- **CORE-151.** A detached migration invocation presents distinct old and
  target records with the same logical record and concept identities. Its
  old record is immutable. Synchronous runner and report callbacks can read
  but must be refused at supported mutation entry points before changing
  provider or transaction state. A runner can edit the detached target.
- **CORE-152.** An ordinary direct schema commit must refuse a property
  binding that introduces an incompatible live fallback between a
  receiver and an ancestor reachable through overlay links, including through
  secondary and transitive parents. Check the effective
  bindings for each affected concept, including derived concepts, even if
  a slot has no value or the concept has no migration head. The definition
  identity, name, type, shape, collection types and reference target must
  agree. A copy-on-write link stops live fallback beyond that link. Refuse
  with `migration_conflict` before publication and identify the receiver,
  live ancestry path, concept, property and both bindings.
- **CORE-90.** Creating an instance is refused with a value error if the
  concept given is not a concept. A name that is not empty is stored as the
  instance's `name` property under the checks of any write, so it is refused
  where the concept has no `name`. An empty name stores none, and is refused
  for a new concept.
- **CORE-91.** An instance can be created together with initial property
  values in one call. Each is checked as a write is. If the name or any
  initial value is refused, nothing of the instance remains in the
  transaction.
  `create_property_definition` creates a property definition and attaches it
  to the named owner concept under the supplied name in one call. The name
  is supplied separately from the initial properties. The call requires an
  available name and validates the definition and its attachment, including
  conflicts in descendant concepts, before admitting either to the pending
  transaction.
- **CORE-95.** A call that takes a concept raises a value error for an
  instance that is not a concept and a key error for one the handle cannot
  see. A concept is a concept of itself: asked whether it is, or extends,
  itself, the answer is yes.
- **CORE-97.** A handle gives the name of a concept. It refuses with a value
  error an instance that is not a concept, and a concept with no name.
- **CORE-92.** The built-in concepts and each built-in property definition
  have UUIDs that are the same in every database. Each is the version 5 UUID,
  under one fixed namespace, of the concept's name, or of `property/`
  followed by the definition's name. The values are listed with the
  interface below.
- **CORE-93.** A new database already holds, before any transaction a caller
  makes, the two built-in concepts and each built-in property definition,
  with the type, required flag, shape and target listed with the interface
  below.
- **CORE-94.** Each property type has one fixed text name, which is the value
  a definition's `property_type` holds. Conversion goes both ways and refuses
  any other text.

### Store properties

- **CORE-110.** A store property is written only in a transaction and is
  committed under that transaction's change number. A transaction that wrote
  only a store property is a change with a number.
- **CORE-111.** A store property is kept with history like any value: a fixed
  handle shows it as it was, and reading it at a change before it was set is
  a key error.
- **CORE-112.** A store property is visible only through the handle it was
  written on. A child does not read its parent's, and a merge never copies
  one.
- **CORE-113.** A store property has no definition, so its value is checked
  against none. It may be keyed.

### Records

- **CORE-60.** It defines the records a database writes to its journal and
  their bytes: a root handle was made; a child handle was made; a handle was
  closed; a transaction began; an instance was created; a value was written;
  a value was removed; a store property was written; a merge. Each mirrors
  one call that changes the database.
- **CORE-64.** Each record carries:
  - a root handle was made: the handle's UUID, its name and its empty
    direct-parent UUID list (CORE-144);
  - child creation records the child UUID and each ordered link's parent UUID,
    mode and complete birth capture;
  - a handle was closed: the handle;
  - a transaction began: the handle, and the version the transaction reads
    at;
  - an instance was created: the instance and its concept;
  - a value was written: the instance, the property, the key and the value,
    with a raw incarnation for every live keyed slot and any authored map
    placement and repeat provenance;
  - a value was removed: the instance, the property and the key;
  - a store property was written: the property, the key and the value;
  - a merge: the handle it copies from, the handle it copies to, the
    version of the child that was copied, and the version of the parent that
    the merge reads at.

  Transaction and merge bases use the canonical capture graph of CORE-137.
  The merge carries both endpoints. Its optional converter-only marker suppresses
  source ordering evidence from merged historical journals.
- **CORE-67.** The record that makes a handle holds the handle's UUID, and
  every later record names the handle by it.
- **CORE-61.** A commit carries its change number, if it has one (CORE-65),
  and everything a replay needs in order to decide nothing for itself,
  including which writes the commit found to change nothing. The number
  belongs to the layer of the handle that the unit's first record names; for
  a merge, whose first record names two, that is the handle it copies to
  (CORE-136). Replaying the records gives the same database, including the
  same instance creation order and captured map order. Commit bodies carry
  resolved schema activation sequences, including activation-owned recipes.
  Map state, counters and schema become visible in the same publication.
- **CORE-65.** Making a root, making a child and closing a handle take no
  change number. Each is recorded as a unit of its own, whose commit says
  where it falls among the numbered changes of its handle. For a child, that
  is the version of its parent it was made at.
- **CORE-66.** A merge is recorded as one unit, with the parent's records: a
  merge record first, with no record of a transaction beginning, then the
  ordinary records of the instances it created and the values it wrote and
  removed in the parent, as one change in the parent's layer. A creation
  record applies to one layer, so the UUID of one instance can be in a
  creation record of each layer that holds it, and a replay accepts that.
- **CORE-68.** A write's record is made when the call is made. A call that is
  refused adds no record, and neither does a read. Where a transaction's
  records write one entry more than once, the last is its write. The records
  of a transaction that is rolled back are never applied. Accepted ordinary
  calls record their raw keyed tuple at call time. Generated bootstrap, merge
  and conversion writes record the resolved effect tuple.
- **CORE-78.** A transaction whose commit finds that nothing changed ends as
  a rollback: it takes no change number, and a replay applies none of its
  records. Its commit call still returns, with the number the handle already
  had (CORE-11).
  A same-value map move is a change, including a terminal delete and reinsert.
- **CORE-74.** Each recorded unit, which is a transaction, a merge or a call
  of CORE-65, has a UUID of its own, given when it starts. Whatever stores
  the records names the unit by that UUID. A retry is a new unit and uses a
  new UUID (CORE-142).
- **CORE-77.** Where a database keeps records, they begin, after the record
  that makes its root, with a transaction on the root that creates the
  built-in concepts and definitions by ordinary records. A replay makes them
  from those records, so a database's records do not depend on what the code
  reading them would make. This bootstrap is the root's first numbered
  change, change 1. Root creation itself remains unnumbered (CORE-65).
  The first root request returns only after bootstrap completes; its initial
  ready version reports local change 1. The first caller transaction that
  changes the root commits as change 2; a no-change transaction returns the
  current number under CORE-78. Child handles inherit the built-ins through
  their captured ancestry and perform no separate bootstrap; their local
  change numbers remain independent (CORE-130).
  A built-in definition that gyldan gains later reaches an older database by
  an ordinary transaction. Replay applies the recorded builtin operations;
  it does not regenerate them from the current manifest.
- **CORE-75.** Records and commits are defined in one schema of `taut`, a
  tool from outside gyldan, and their bytes are that schema's deterministic
  CBOR encoding (RFC 8949, section 4.2), so one record has one form. The C++ types of the records are
  generated from the schema and belong to this repository. No Python package
  uses the schema.
- **CORE-76.** A value in a record carries no separate mark of its type. Its
  type is the arm of the schema's choice that holds it: text, a 64-bit
  integer, a float, an integer of any size, a boolean, an explicit null or a
  reference. A null reference is the reference arm with no target. A key's
  kind is told the same way, so keys of different kinds stay different
  entries. An integer of any size is written exactly, its magnitude most
  significant byte first (BIGINT-13 of gyldan-bigint).
- **CORE-62.** The encoding is the same on every machine and has a version.
  The version is named here and kept once beside the records by whatever
  stores them. It is not in each record.
  Application encoding 2 carries map placement. An earlier alpha encoding
  is refused on warm open and before journal replay.
- **CORE-63.** Records hold values as the model defines them. Nothing derived
  for a storage structure, such as an encoded key, is in a record. A record
  names an instance, a handle and a transaction by UUID, never by a number
  that exists only while a database is open. It names a property by the
  property's name beside the owning instance's UUID. A map activation proof
  additionally names its effective definition and supplying schema coordinates.
- **CORE-69.** Bytes that are not a record or a commit are refused with the
  shared error of gyldan-base, with the reason that describes the bytes:
  they end early (`cut_short`); they are of a kind or a version that is not
  known (`unknown_kind`); a value is outside what its place allows
  (`invalid_value`); a value is not in its one form (`not_canonical`); a
  part that must be present is absent (`missing`); or bytes follow the end
  (`trailing_bytes`).

### Conformance

- **CORE-70.** It supplies a conformance suite: tests of the model's rules,
  written against the abstract interface, that any implementation is run
  through.
- **CORE-72.** The suite takes from each implementation a way to make a new
  database and a way to open the same database again. It includes cases that
  check that a database opened again reads, lists, queries and refuses
  exactly as before.
- **CORE-71.** The suite includes a long random run, checked at every step
  against a model small enough to read.

## Interface (proposed)

Namespace `gyldan::core`.

```cpp
using base::Uuid;
using bigint::BigInt;

class ChangeNumber;                     // typed number of one handle's layer (CORE-130): compare, first(), next()
class ChangeNumberCodec {               // CORE-17: the one place a change number meets an integer
public:
    static ChangeNumber  from_external(std::uint64_t) noexcept;
    static std::uint64_t to_external(ChangeNumber) noexcept;
};

struct LayerChange { Uuid handle; ChangeNumber change; };   // CORE-138: one change, by its handle and its number
enum class TransactionStatus { committed, not_committed, unknown };
struct TransactionOutcome {
    TransactionStatus status;
    std::optional<ChangeNumber> change;                    // only a committed numbered change
};

class Version {                         // CORE-131, CORE-137
public:
    explicit Version(const taut::CaptureGraph& graph);
    const std::vector<LayerChange>& layers() const noexcept;
    friend bool operator==(const Version&, const Version&);
};

enum class PropertyType { string, number, bigint, boolean, null, concept_instance, unknown };
std::string_view type_name(PropertyType);          // CORE-94: "string", "number", "bigint", "boolean",
PropertyType     parse_type(std::string_view);     //   "null", "concept_instance", "unknown"; throws ValueError
enum class HandleMode { overlay, cow };
enum class Required { required, optional };
enum class Pinning { live, fixed };
enum class InTransaction { open, none };

class Value {                           // CORE-50, CORE-55
public:
    static Value string(std::string);
    static Value integer(std::int64_t);
    static Value real(double);
    static Value bigint(BigInt);
    static Value boolean(bool);
    static Value null();
    static Value reference(const Uuid& target);
    static Value null_reference();
    PropertyType type() const noexcept;             // never unknown
    // is_string(), is_integer(), is_real(), ... and as_string(), as_integer(), ...
    friend bool operator==(const Value&, const Value&);
};

enum class KeyKind { none, boolean, integer, real, text };     // in the order of CORE-54

class Key {                             // CORE-50 to CORE-52, CORE-54, CORE-56
public:
    static Key none();
    static Key index(std::int64_t position);
    static Key integer(const BigInt&);  // the same key as index() where it fits 64 bits
    static Key text(std::string);
    static Key flag(bool);
    static Key real(double);            // throws ValueError for NaN
    bool is_none() const noexcept;
    KeyKind kind() const noexcept;
    bool                        as_flag() const;
    std::optional<std::int64_t> as_index() const;   // empty for an integer that does not fit 64 bits
    BigInt                      as_integer() const;
    double                      as_real() const;
    const std::string&          as_text() const;
    friend bool operator==(const Key&, const Key&);
    friend bool operator<(const Key&, const Key&);
};

struct PropertyRef { Uuid instance; std::string property; Key key; };
struct InitialProperty { std::string property; Key key; Value value; };            // CORE-91
struct PropertyDefinition { std::string name; Uuid definition; };                  // the name and the definition's instance
struct PropertyReading {                                                           // CORE-7
    std::optional<Value> value;
    std::optional<Uuid>  definition;    // empty if the instance's concept has no such property
    Required             required;
    std::optional<Value> default_value;
};

// Conditions (CORE-41 to CORE-49, CORE-120)
// Condition, Look, Bound, Test and their kind tags are the Query-owned
// types configured for Core's Value/Key interfaces and re-exported here.
// Their complete required surface is specified in gyldan-query's proposed
// interface (QRY-2); Core declares no separate condition classes.
// Exact value/key-trait template spelling remains a provider API proposal.

class QueryMetadata;                    // proposed owning view/schema result contract, CORE-146
class QueryResult {
public:
    Uuid instance_uuid() const;
    Uuid concept_uuid() const;
    const QueryMetadata& metadata() const; // owned with the result; no database lookup
};
class InstanceCursor {                  // yields each matching instance once (CORE-48)
public:
    std::optional<QueryResult> next();   // CORE-122, CORE-146; exact result shape proposed
};

class Handle {
public:
    virtual ~Handle() = default;

    // The handle itself
    virtual Uuid uuid() const = 0;                                     // CORE-25
    virtual std::string label() const = 0;                             // CORE-29
    virtual Uuid database() const = 0;                                 // CORE-28
    virtual bool is_same_view(const Handle&) const noexcept = 0;       // CORE-28: the value's operator==
    virtual Version version() const = 0;                               // CORE-135
    virtual Pinning pinning() const noexcept = 0;                      // live, fixed
    virtual std::unique_ptr<Handle> at(ChangeNumber) const = 0;        // a change of this handle's layer: CORE-133
    virtual std::unique_ptr<Handle> at(const Version&) const = 0;      // CORE-4, CORE-30, CORE-31
    virtual std::unique_ptr<Handle> fixed() const = 0;                 // CORE-5: at(version())
    virtual std::unique_ptr<Handle> create_handle(HandleMode) = 0;
    virtual std::vector<std::unique_ptr<Handle>> children() const = 0; // CORE-21
    virtual void close() = 0;                                          // CORE-23, CORE-27

    // Transactions
    virtual InTransaction in_transaction() const = 0;
    virtual void start_transaction() = 0;                              // throws WriterBusy, StateError
    virtual ChangeNumber commit() = 0;                                 // CORE-11: a number of this handle's layer
    virtual void rollback() = 0;

    // Instances
    virtual Uuid concept_of(const Uuid& instance) const = 0;
    virtual Uuid find_concept(std::string_view name) const = 0;
    virtual std::optional<Uuid> try_find_concept(std::string_view name) const = 0;
    virtual std::string concept_name(const Uuid& of_concept) const = 0;                // CORE-97
    virtual Uuid create_instance(const Uuid& of_concept, std::string_view name,
                                 const std::vector<InitialProperty>& initial = {}) = 0; // CORE-90, CORE-91
    virtual Uuid create_property_definition(const Uuid& owner, std::string_view name,
                                            const std::vector<InitialProperty>& initial) = 0; // CORE-91
    virtual bool concept_is_a(const Uuid& of_concept, const Uuid& ancestor) const = 0;

    // Properties
    virtual Value get(const Uuid& instance, std::string_view property, const Key& = Key::none()) const = 0;
    virtual std::optional<Value> try_get(const Uuid& instance, std::string_view property,
                                         const Key& = Key::none()) const = 0;      // CORE-6, CORE-9
    virtual PropertyReading reading(const Uuid& instance, std::string_view property) const = 0;   // CORE-7
    virtual void set(const Uuid& instance, std::string_view property, const Key&, const Value&) = 0;
    virtual void remove(const Uuid& instance, std::string_view property, const Key& = Key::none()) = 0;
    virtual std::vector<Key> keys(const Uuid& instance, std::string_view property) const = 0;   // CORE-54
    virtual std::vector<PropertyDefinition> own_property_definitions(const Uuid& of_concept) const = 0;
    virtual std::vector<PropertyDefinition> all_property_definitions(const Uuid& of_concept) const = 0;
    virtual std::optional<PropertyDefinition> property_definition(const Uuid& of_concept,
                                                                  std::string_view property) const = 0;

    // Store properties
    virtual std::optional<Value> try_get_store(std::string_view property, const Key& = Key::none()) const = 0;
    virtual void set_store(std::string_view property, const Key&, const Value&) = 0;

    // Queries
    virtual InstanceCursor instances_of(const Uuid& of_concept) const = 0;
    virtual InstanceCursor find(const Uuid& of_concept, const Condition&) const = 0;

    // History: receiver-local navigation and owned captured item state (CORE-147/148).
    virtual std::optional<LayerChange> previous_transaction(ChangeNumber before) const = 0;
    virtual std::optional<LayerChange> next_transaction(ChangeNumber after) const = 0;
    virtual HistoryCursor instance_history(const Uuid& instance) const = 0;
    virtual HistoryCursor property_history(const PropertyRef& property) const = 0;
    virtual LayerChange last_change(const Uuid& instance) const = 0;
    virtual std::optional<LayerChange> change_before(const Uuid& instance, const LayerChange&) const = 0;
    virtual std::vector<LayerChange> changes_touching(const std::vector<PropertyRef>&) const = 0;
    virtual ChangeNumber merge_to_parent(const std::vector<PropertyRef>& selection) = 0;   // CORE-136: the
    virtual ChangeNumber merge_all_to_parent() = 0;                                        //   parent's number
};

class Storage {
public:
    virtual ~Storage() = default;
    virtual std::unique_ptr<Handle> get_handle(std::string_view key) = 0;      // CORE-20, CORE-24
    virtual TransactionOutcome transaction_outcome(const Uuid& handle, const Uuid& transaction) const = 0; // CORE-141
};

// Errors (CORE-53). Each has reason() returning a named reason. The reasons of
// StateError include read_only (CORE-18), forked (CORE-139), and the proposed
// stale_after_io_failure reason (CORE-143).
class KeyError   : public std::out_of_range {};
class ValueError : public std::invalid_argument {};
class StateError : public std::logic_error {};
class WriterBusy : public StateError { public: const Uuid& unit() const; };
class CommitOutcomeUnknown : public std::runtime_error {
public:
    Uuid handle_uuid() const noexcept;                    // CORE-140
    Uuid transaction_uuid() const noexcept;
};
```

Records:

```cpp
enum class RecordKind { root, child, close, begin, create, set, remove, set_store, merge };
struct Record;                          // generated from the schema (CORE-75): one of the kinds, with its
                                        //   properties (CORE-64)
struct CommitBody;                      // generated from the schema: what CORE-61 and CORE-65 require
using RecordBytes = base::Bytes;
class RecordEncodingVersion;            // CORE-62: named here, kept beside the records by whatever stores them

RecordBytes encode(const Record&);
RecordBytes encode(const CommitBody&);
Record      decode_record(base::ByteView);        // throws base::Damaged, by the reasons of CORE-69
CommitBody  decode_commit(base::ByteView);        // the same
```

What the conformance suite takes from an implementation (CORE-72):

```cpp
template<class World>
concept ConformanceWorld = requires(World& world) {
    { World::name } -> std::convertible_to<std::string_view>;
    { world.create() } -> std::same_as<std::unique_ptr<Storage>>;   // a new, empty database
    { world.reopen() } -> std::same_as<std::unique_ptr<Storage>>;   // the same database, opened again
};
```

The built-in concepts and their property definitions are defined here as
named constants with fixed UUIDs (CORE-92, CORE-93). The namespace of
CORE-92 is `56f5715e-1c28-51b0-9d9a-bc13c4544663`.

| Concept | UUID | `name` | `python_name` |
| --- | --- | --- | --- |
| `concept` | `92bf4a45-2d96-5038-868e-e92ccefc6052` | `concept` | `Concept` |
| `property` | `0a99b202-ba30-5448-937c-34fd2983fb63` | `property` | `Property` |

Both are instances of `concept`.

| Definition | On | UUID | Type | Required | Shape | Target concept |
| --- | --- | --- | --- | --- | --- | --- |
| `name` | `concept`, `property` | `e3cffd5e-dfe4-5611-adf1-a8bce63a5eb6` | `string` | yes | | |
| `python_name` | `concept`, `property` | `5e829a95-8801-5c50-9123-a1505d8c44e2` | `string` | no | | |
| `properties` | `concept` | `f3f25d2f-3419-5585-a4d2-3f6641f632e9` | `concept_instance` | no | `map` | `property` |
| `extends` | `concept` | `f3876d77-9599-53f7-9f40-a8ae3022697e` | `concept_instance` | no | `map` | `concept` |
| `property_type` | `property` | `3b650e6c-8467-543d-9771-ce9113cac802` | `string` | yes | | |
| `required` | `property` | `9def06b4-4e4e-5edf-8033-83e667f95a0e` | `boolean` | yes | | |
| `default` | `property` | `de459e6c-f541-56ae-a09b-4041d4637ca0` | `unknown` | no | `scalar` | |
| `shape` | `property` | `730dfd35-5027-5b06-b70d-189adc16e666` | `string` | no | | |
| `element_type` | `property` | `987953db-2d6c-50d9-9675-07bce176a9d0` | `string` | no | | |
| `value_type` | `property` | `4229c350-b547-58b5-90ca-1f163f853645` | `string` | no | | |
| `target_concept` | `property` | `bb61bdfb-580f-5566-801a-a8c3bcae1686` | `concept_instance` | no | | |
| `validator` | `property` | `e470b9aa-3089-5cf8-a103-06d497f91c29` | `string` | no | | |

`name` and `python_name` are each one definition, shared by the two
concepts. Each definition is an instance of `property` and holds its own
`name`, `property_type` and `required`, and its `shape` and `target_concept`
where the table gives one. `python_name`, `shape`, `element_type` and
`value_type` are kept for whatever generates classes from concepts; the
database writes them when it is made and does not read them.
The shared `name` definition carries the value-only `is_identifier` rule
with `$self` as its operand. A property definition without `validator`
has no rule.

## Tests required

- The conformance suite itself, which this repository cannot run alone: it is
  run by [gyldan-memory](../../gyldan-memory/dev-docs/REQUIREMENTS.md) and
  [gyldan-shared](../../gyldan-shared/dev-docs/REQUIREMENTS.md).
- Values and keys: equality and order across kinds; one form per integer key;
  the float key rules; a key's kind and content read back; no value of type
  unknown and none whose content disagrees with its type; the type names both
  ways.
- Records: every kind out and in; a version written as pairs; one record
  encoded twice gives the same bytes; every malformed form refused, each by
  its reason (CORE-69); the bytes of a fixed set of records checked against
  vectors kept here.
- Versions: equality by graph, with canonical binary and text round trips (CORE-137).
- Conditions: every node and leaf read back as it was made; a look at one
  entry with no key refused.

The conformance suite covers at least:

- Transactions: several handles in a transaction at once (CORE-14); a read
  inside a transaction (CORE-15); each call refused for its state (CORE-16);
  a write that changes nothing; a transaction that changes nothing takes no
  number (CORE-78).
- Change numbers and versions: a child and its parent numbered apart
  (CORE-130); the version of a root, of an overlay before and after its
  parent commits, and of a copy-on-write child (CORE-131, CORE-135); an
  overlay's transaction during which its parent commits (CORE-15); a handle
  fixed at one of its own changes reading its parents at that change's base,
  two levels deep (CORE-132, CORE-133); a merge numbered by the parent
  (CORE-136).
- Handles: one root (CORE-24); the UUID and label of a handle, the same after
  opening again (CORE-25, CORE-29); both modes, one property at a time
  (CORE-26); equality and the database of a handle (CORE-28); a closed handle
  (CORE-27); refusal of both child modes while the parent's transaction is
  open, including the named reason and preservation of pending writes and
  child membership (CORE-21).
- Merges: each of CORE-100 to CORE-109, including a merge that creates
  instances, one that carries a removal, one that changes nothing and each
  refusal.
- History: each of CORE-31 to CORE-37, with each change named by its handle
  (CORE-138).
- Queries, run through a handle so that every provider is checked: numbers
  compared by value (QRY-10 of gyldan-query); a test where there is no value,
  negation, and an "equals" on a default's value where there is no value
  (QRY-11); empty all-of and any-of (QRY-12); ranges of each type (QRY-13);
  each refusal of CORE-47, at any depth of the tree; a cursor read after a
  later commit (CORE-48). gyldan-query tests the meaning itself; these
  conformance tests check that a provider's queries keep it.
- Values and keys through a handle: the order of listed keys (CORE-54); a
  list shortened (CORE-57); an empty property name (CORE-58); a removal
  (CORE-59); a read with no value, and one of an instance not seen (CORE-9);
  `required` and `default` not applied (CORE-8).
- Concepts and definitions: several parents, a cycle, a wrong key and two
  definitions under one name (CORE-80 to CORE-83); ancestry at an earlier
  change and in a child (CORE-84); each check of CORE-86 to CORE-91 and
  CORE-98; a value read after its property is taken away (CORE-96); the
  built-in concepts and definitions of a new database, each UUID and each
  listed value (CORE-92, CORE-93).
- Store properties: each of CORE-110 to CORE-113.
- A database opened again: definitions, queries, ancestry, a merge and the
  order of creation, each read and refused as before (CORE-72).
- Unknown commit outcomes: the error identifies the owning handle and
  transaction. After reopening, lookup distinguishes committed with its
  handle-local change number, known non-commit, and insufficient evidence.
  Querying another handle cannot return the first handle's outcome. An
  unnumbered committed operation has no change number (CORE-140, CORE-141).
- Confirm a failed attempt did not commit, retry with a fresh UUID and
  verify reuse of the available change number only when no intervening
  change took it. The failed attempt's lookup never becomes the retry's
  success merely because their candidate change number matched. Repeat
  with independent parent and child numbering and a successful no-change
  transaction (CORE-142).
- After commit I/O failure, use retained C++ handles/instance operations to
  read pending and previously unread scalar, collection, reference and schema
  values. The Python conformance suite must observe the same state and named
  refusals. New handles, fixed views, transactions and every mutation refuse.
  Keep the old objects alive through fresh-session recovery, later commits
  and reuse of abandoned allocations; old reads stay unchanged and old
  objects never become writable. Include other handles and pending edits in
  the failed session. Explicit close and ordinary non-I/O refusal retain
  their separate behavior (CORE-143).
- Inject a known noncommitted staging append I/O failure after earlier accepted
  changes to existing instances, collections, references, schema and pending
  creations. Retain live wrappers and collection proxies, including previously
  uncached properties: they all return to the pinned transaction-start view;
  pending-only instances disappear. Catch the immediate exception, then verify
  that each end path (commit and rollback in separate attempts) raises the
  original failure and ends the transaction. A new transaction on the same
  handle/session succeeds after internal writer recovery, using the same old
  instances and fresh attempt UUID; no change number was consumed by failure.
  A second end reports no transaction, and the old failure never contaminates
  a later successful transaction. Independent-unit transactions, prior captured
  immutable views, recovery refusals and commit-outcome-unknown behavior remain
  distinct. Python binding/object tests must exercise cache invalidation after
  an intermediate query flush fails as well as at transaction exit (CORE-149).
- Handle ancestry: root with an empty parent list, including root UUID equal
  to logical database UUID; child and grandchild with one direct parent
  each; missing/foreign parents, self-parenting and indirect cycles refuse
  before exposure. Exercise mixed parent modes and ordered direct links.
  Record round trips preserve list shape without confusing it with the full
  ancestor version or concept inheritance (CORE-144).
- Where rebuilding exists, a new current read or transaction during rebuild
  refuses by name. No intermediate root or change number escapes. Reads
  already holding complete views finish, and retained stale snapshots remain
  readable. Current reads resume only after complete publication (CORE-145).
- Query/list results carry actual concept identities and complete needed
  schema/view metadata before exposure. Construct a previously uncached
  derived concept instance with no follow-up identity/schema lookup. Check
  distinct pending query and committed class-schema views, explicit absence
  of an uncommitted concept from the latter, recursive schema references,
  deduplication and retained metadata lifetime (CORE-122, CORE-146).

CORE-18 is tested where a database can be opened to read only, and CORE-77
where records are kept: both in gyldan-shared. CORE-139 is tested by each
implementation.

## Out of scope

- Any implementation of the interface.
- The Python form of the interface:
  [gyldan-core-py](../../gyldan-core-py/dev-docs/REQUIREMENTS.md).
- Objects generated from concepts, folders and migrations as a caller sees
  them: [gyldan-python](../../gyldan-python/dev-docs/REQUIREMENTS.md).
- Deleting an instance. The interface has no call for it (open decision 6).

## Settled choices

Choices that need no further decision.

- **A handle is a value.** Copies of it share one implementation. The
  signatures above return owning pointers; they are to be read as returning
  such values.
- **A concept is made with the ordinary calls:** `create_instance` on the
  built-in concept, and `set` for its properties.
- **The database applies neither `required` nor `default`** (CORE-8). The
  caller is given both and applies them.
- **A merge overwrites** (CORE-106). It detects no conflict.
- **A closed handle still reads** (CORE-23, CORE-27).
- **Concept names are unique** among the concepts a handle can see
  (CORE-86).
- **A store property may be keyed** (CORE-113).

## Deferred

Not in the first build. Each is an addition that can be made later without
undoing what is built first.

- **Queries through an index.** See gyldan-engine. Nothing in this
  interface changes when they are added: a query returns the same instances
  with or without an index, with the same result metadata. Scan-based queries
  suffice for the first alpha. Indexing is a near-term post-alpha priority,
  expected to be needed before production release; exact release criteria
  are not fixed here. A per-concept instance index is optional for alpha.

Decisions that go with them, to be made then:

- **What a query returns for a handle fixed at an earlier change,** once
  queries use indexes.

## Open decisions

1. **Resolved: receiver-local transaction navigation and captured item history**
   (CORE-36/37, CORE-147/148), agreed 17 November 2026. Transaction navigation
   stays in the receiver. Item history follows recorded visible ancestry and
   overrides, returning a qualified source and owned reconstructed state.
   Example: B:20 title, A:11 author, B:15 title, A:5 creation; the A:11 snapshot
   retains B:15's title. A copy-on-write child created before A:11 omits it.
   A source number in an ancestor is never used as a child-local `at` number.
   This item retains its number for references to decision 1.
2. **A property's name is held in two places** (CORE-85): the key under which
   a concept's `properties` holds the definition, and the definition's own
   `name`. Either a write that would make the two differ is refused; or the
   key alone is the name and the definition's `name` only informs; or the two
   may differ.
3. **What a merge does with a definition the child added to a concept the
   parent already sees.** Carry the definition with the value; refuse the
   merge; or leave it, so that the parent can read the merged value and
   cannot write it.
4. **Whether a merge checks what it writes as an ordinary write is checked.**
   If it does not, a merge can bring two concepts with one name into the
   parent, against CORE-86, and a lookup by name must then say which it
   finds. If it does, a merge can be refused for what it carries.
5. **Resolved: bootstrap is root change 1** (CORE-77), agreed 17 November
   2026. Root creation remains unnumbered; the ordinary recorded bootstrap
   transaction takes change 1, and the first changing caller commit takes
   change 2. The root is ready for callers only after bootstrap succeeds.
   This supersedes the change-0/direct-unjournalled-baseline alternative.
   This item retains its number so references to decision 5 remain stable.
6. **Whether an instance can be deleted,** and what its history then shows.
   The interface has no call for it.
7. **Which calls on a handle and a storage may be made from several threads
   at once.** At the least, reads through a handle fixed at a change (see
   gyldan-memory). Beyond that: one thread at a time for each handle; or any
   read from any thread; or every call.
8. **Resolved: refuse child creation during the parent's open transaction**
   (CORE-21), agreed 17 November 2026. Both overlay and copy-on-write child
   creation raise `StateError(transaction_open)` before UUID, journal,
   factory or storage effects; the parent's pending transaction is unchanged.
   Keep this item number stable for existing references to decision 8.
9. **Whether to expose the properties a given change touched.** Transaction
   outcome lookup is settled and required by CORE-140 through CORE-142.
10. **Where a listing puts instances of a child and of its parents**
    (CORE-121; see ENG-44 of gyldan-engine): in one order of creation across
    the handles, or each handle's in turn; and where an instance that both a
    child and its parent hold after a merge falls. Decided with it:
    - whether CORE-109 stands as written. Keeping the place an instance had
      in a child needs one order of creation across handles whose writers
      commit at the same time;
    - whether a query yields its instances in the order of a listing, or in
      no stated order.
11. **Which versions a handle can be fixed at** (CORE-31). Any version whose
    handles and changes exist; or only one in which each parent's number is
    at or after the base recorded by the change named for its child
    (CORE-135), since any other can show a reference to an instance the view
    cannot see.
12. **Whether a reference is held to its definition's target concept**
    (CORE-89). Either a write of a reference to an instance that is neither
    of the target concept nor of a concept that extends it is refused with a
    value error; or the database checks only that the handle can see the
    instance, and the target concept is for a layer above, which makes
    objects from concepts.
