# gyldan-catalog design

Status: implementation and generic memory/native conformance validated 17 November
2026. See [VALIDATION.md](VALIDATION.md) for the eleven-environment results and
the boundary with owner-supplied journal/mapped private-format readers.
Requirement identifiers refer to [REQUIREMENTS.md](REQUIREMENTS.md).
[API.md](API.md) now selects exact interfaces and naming;
[COMMON_HEADER.md](COMMON_HEADER.md) selects the version-one layout and
validation order. Those contracts supersede the earlier proposals below.
They do not amend requirements or claim provider integration/runtime results.
CAT-13/17/21/26 define logical database, file and owning-handle identity plus
the direct-parent handle list. CAT-16/23/24 retain CRC-32C content reporting
and private-header interpretation by kind owners, supplied through shared.
CAT-64 keeps common headers and established ancestry immutable after naming.
CAT-39/52 require a complete directory/header inventory for
every open before database selection, including named selection.

## Responsibility and boundary

The catalog owns common file identity, names, header parsing, relationships,
discovery, staged creation and folder-scoped identity for copied databases. It
answers what a folder contains and reports inconsistencies. It does not decide
whether to recover a journal, rebuild a segment, discard a file or make a
database usable after damage.

Its only production dependencies are [gyldan-base](../../gyldan-base/dev-docs/DESIGN.md)
for bytes, semantic quantities, UUIDs, checksums and errors, and
[gyldan-files](../../gyldan-files/dev-docs/REQUIREMENTS.md) for folder/file
operations. Test dependencies are gyldan-testing and GoogleTest. There is no
dependency on journal, mapped, shared, core, the engine or the Python model.
Those consumers supply kind-specific metadata and callbacks through a generic
catalog contract.

An implementation agent may change this repository's source, tests, build
description and documentation. Dependency changes are outside that scope;
coordinate interfaces with their owners. This documentation revision changes
only this member's requirements and design. Follow the [shared brief](../../dev-docs/DESIGN_BRIEF.md),
[contract record](../../dev-docs/DEPENDENCY_CONTRACTS.md) and
[C++ standards](../../dev-docs/CPP_CODING_STANDARDS.md).

## Public values and contracts

`DatabaseId`, `FileId` and `UnitId` are distinct semantic UUID types.
`DatabaseId` identifies the logical database, not its directory; `FileId`
identifies this file; `UnitId` is the owning handle's UUID. The root handle
may reuse the database UUID or have a distinct UUID. Uniqueness checks use
the appropriate identity domain, so equal root/database bytes are not an
error. The catalog does not interpret model values held by a handle.
`FileKind` is eight bytes;
the initial known codes are ASCII `journal `, `segment ` and `root    `.
`FileRole` names a metadata role, including the database's root-handle
journal, a child-handle journal, unit publication or unit segment. The
root-handle journal has journal kind and is unique per database. It is not
a mapped root file. Journal ownership is carried by its unit UUID.
`DatabaseStem` is the symbolic name obtained from the root journal filename;
it is distinct from the model's root-handle label.

`HeaderLayout` contains typed offsets for common identity and direct-parent
fields, the kind-specific header and body. Consumers use these returned
offsets, never their own constants for the common header. Kind owners choose
their own major/minor version and kind-header bytes. The catalog has a
registry value describing supported kind-major pairs; callers can extend it
without changing the fixed prefix or linking kind implementations into catalog.

`DatabaseFiles` is an owning, immutable observation of one folder scan. It
contains all observed headers, named problems and the handle-parent graph, not
live file objects. An entry retains its observed physical identity, raw name
and file UUID, database UUID and unit UUID; opening it later must revalidate
those values. A change to the folder does not mutate an earlier observation.
Each handle observation retains one agreed direct-parent list or a conflict
containing every disagreeing file. Parent entries are `UnitId` values and
never resolve through the file-UUID index.
Each database open creates a fresh full inventory, preserving all database
observations and unassigned folder diagnostics before it applies a selector.
A prior observation may help a running open perform exact file lookups; it
cannot replace the next open's required scan.

The proposed operations are:

| Operation | Contract |
| --- | --- |
| `read_header(bytes)` | Pure bounded parser; distinguishes not-ours, truncated, damaged, unsupported and valid metadata. |
| `encode_header(common, kind_bytes)` | Canonical initial bytes plus `HeaderLayout`; the kind owner supplies its private header unchanged. |
| `KindReaders` | Per-catalogue functions supplied by shared, keyed by supported kind/format; return validated lifetime and optional closed-content CRC-32C. |
| `name_of(context, header)` | Generate the shared database stem plus the role-specific suffix from agreed file coordinates. |
| `lookup(context, header)` | After initial inventory, open an observed/known file by exact name and revalidate UUID, role and physical identity. It is not a database-opening shortcut. |
| `scan()` / `databases()` | Fresh full directory/header inventory, grouped by database and unit ownership, including renamed family files and kind-reader results. |
| `database(id or selector)` | Selects from the full inventory made for this open; preserves other databases and folder diagnostics without using a direct-name bypass. |
| `parents_of(unit)` | Returns the owning handle's agreed direct-parent list, or a named ancestry conflict; the root list is empty and a first-build child's list has one entry. |
| `create_file(context, header, kind_bytes, write_body)` | Catalog generates the name from the supplied stem/coordinates, writes the common header and invokes the kind owner before staged publication. |
| `lock_file_of(database, owner, purpose)` | Deterministic per-owner/purpose lock basename; returns no held lock. |

Exact C++ spellings remain provisional. `root_journal()` identifies the
symbolic database entry point; `root(unit)` identifies a unit's mapped root
file. `DatabaseInfo` carries the database UUID, optional stem and optional
root-journal filename. Missing/conflicting roots retain their diagnostics.
`DatabaseSelector` explicitly distinguishes a stem from a root-journal
filename. A directory-only open requires exactly one database, never the
first entry returned by a folder listing. Both directory-only and explicit
selection run the same complete metadata scan first.

## Common header format

### Fixed identity envelope

The selected version-one envelope is canonical big-endian bytes, never a
native C++ struct image. Padding and reserved bytes are zero. The fixed prefix
is 32 bytes and retains its positions in future formats:

| Offset | Width | Field |
| --- | --- | --- |
| 0 | 8 | Family signature `89 47 59 4c 0d 0a 1a 0a` |
| 8 | 8 | Kind code |
| 16 | 2 | Kind major version |
| 18 | 2 | Kind minor version |
| 20 | 4 | Total header length, ending at the body |
| 24 | 4 | Common envelope length, ending at the kind header |
| 28 | 2 | Common envelope major version |
| 30 | 2 | Common envelope minor version |

The fixed identity area follows in this order:

| Offset | Width | Field |
| --- | --- | --- |
| 32 | 16 | Database UUID |
| 48 | 16 | File UUID |
| 64 | 16 | Owning handle/unit UUID |
| 80 | 2 | Role code |
| 82 | 2 | Role payload byte length |
| 84 | 4 | Direct-parent handle count |
| 88 | 4 | Extension-area byte length |
| 92 | 4 | Reserved, zero |
| 96 | Variable | Role payload, parent UUID list, extensions, zero alignment padding, then common CRC-32C |

Every variable field carries an explicit typed byte length or count. The
owning handle UUID is a mandatory fixed field, not optional role payload.
The parent list consists of `count` consecutive 16-byte handle UUIDs; it has
no file kind, file identity, location, checksum or content extent. The root
uses count zero. A first-build child uses count one, while the wire shape is
already a list. A safely decoded larger list is reported as unsupported
first-build inheritance rather than silently selecting its first entry.

Optional extensions are length-delimited records with type (2), flags (2),
value length (4), value and zero padding to eight bytes. All padding before
the final four-byte common CRC-32C is zero and chosen so the entire common
header length is a multiple of eight. The CRC covers every preceding common
header byte, including the parent list and padding. This field order and
width, rather than native type sizes, defines the proposed wire format.

The parser checks prefix availability, the format's smallest/largest length,
nested lengths, checked sums and alignment in CAT-70 order; it never allocates
the declared size before validating the fixed length. The checked product of
parent count and UUID width must fit inside
the common bytes. No native integer arithmetic may wrap while calculating
extents. CAT-70 determines the order of externally reported validation faults.

The common checksum covers the fixed prefix and all common-header bytes
before the checksum, including parent handle UUIDs (CAT-13). It does
**not** cover the kind header or body. Otherwise a journal's mutable end state
or a segment's seal update would invalidate catalog identity. Kind owners
checksum their own fields. The prefix's length fields still protect every
boundary.

Common identity and parent-list fields precede the common checksum. The
common header ends at an eight-byte boundary, followed by the kind header.
There are no catalogue-owned closure slots. The kind header's end is also padded to an
eight-byte boundary. All offsets are returned in `HeaderLayout`. Catalog owns
these bytes and layout definitions; journal and mapped must not restate them.

CAT-64 makes the whole common header immutable once the file has its real
name. This includes handle ancestry; a kind-header update cannot authorize a
common-header rewrite. Opening a copied folder grants no exception to CAT-64.

Unknown optional extension fields are skipped by their encoded length. A
future minor version may add optional metadata but cannot make an old field
change meaning or introduce a new mandatory interpretation; that requires a
major version. The identity checksum still covers unknown extension bytes.
An older minor version is also accepted, with optional properties it lacks
reported as absent (CAT-12); missing optional fields are not fabricated from
unrelated bytes.
Unknown kinds and unknown majors remain visible as named observations, but
their files are not handed to a kind owner as usable files.

### Handle ancestry and creation boundary

Shared supplies a handle's logical database UUID, owning handle UUID and
complete direct-parent list when it creates that handle. Every journal,
mapped root and segment created for the handle repeats the same list.
Catalog validates the immutable common bytes before publication; it never
fills parent entries later or reparents an existing handle. A precreated
segment therefore needs only the handle's already established ancestry,
not the eventual addresses, generations or checksums of its stored objects.

For the first build the unit owning the root-handle journal has no parents,
and each child has exactly one. Catalog groups ancestry by logical database
and owning handle. It compares every file's list within that group and
reports disagreements without choosing a winning header. The proposed codec
preserves list order; no multiple-parent inheritance precedence is assigned.
Repeated parent IDs are a named invalid relationship. Parent resolution,
self-parent checks and indirect-cycle detection operate on handle IDs only.

A segment object referring to a later segment creates no catalog ancestry
edge. CAT-21 does not order segment allocation or prohibit object-pointer
cycles. Kind-specific file-chain fields remain owned by their kinds; they
are not a second common-header dependency graph.

### Lifetime and closed-file digest

CAT-23 defines an owner-supplied reader for each private kind header. The
catalogue validates the common header, selects the matching reader and gives
it bounded kind-header bytes. The result contains named validation status,
lifetime and an optional `base::Checksum32` for closed contents. Exact C++
spelling remains proposed; closed state requires a recorded CRC-32C value.

Shared supplies the journal, segment and root readers to each catalogue
instance. They are ordinary collaborators, with no global registry and no
catalogue dependency on journal or mapped. A missing reader or unsupported
format is an explicit unsupported result, never a guessed lifetime. I/O
failures remain I/O failures; no header reader performs body reads or writes.

Journal owns its immutable-header validation and reports `written` in the
first build. Mapped owns segment/root interpretation: a valid segment seal
reports `closed` and its recorded CRC-32C, an invalid seal reports unsealed
under MAP-24, and a root remains `written`. Other damaged kind metadata is
reported by name. A reported lifetime is not permission to write a segment
or proof that its body has been verified.

Catalogue uses these observations for lifetime and recorded-checksum
reporting, mutable-file second-name checks and ordinary copied-folder
validation. Mapped verifies actual segment bytes against its own recorded
CRC-32C. Parent lists carry no expected file checksum and trigger no
cross-file checksum comparison. Common headers
remain immutable, and all closure state stays in the owning kind's header.
There is no second catalogue closure record or checksum of the whole private
header in place of the selected content checksum.

Tests supply independent readers to two catalogue instances, exercise each
named validation result and prove that scans read only headers and mutate
nothing. Owner integration tests cover written journals/roots, valid seals,
invalid seals, recorded-checksum reporting and body corruption that only mapped's
content verification detects.

## Discovery, graph validation and cost

A `Catalog` borrows one `Folder` for its lifetime and owns no process-global
state. The folder is the `.gyldan` folder itself; any higher-level path-to-
folder convention belongs to shared. Folder identity plus database UUID is
the runtime database namespace. Identical UUIDs in another folder are never
joined, and two catalog instances on one folder remain independent observers.
This runtime scoping does not turn the stored logical database UUID into a
directory identity or require it to change when the folder is copied.

Every database open performs these discovery steps before selecting its
database, including an open by symbolic stem or root-journal filename:

1. Obtain published entries, excluding the provider's staging namespace and
   known operational lock names and the reserved diagnostic `logs` entry
   (CAT-57). Open candidates using ordinary Files filename
   resolution; retain opened-handle physical identity and link count. Catalog
   performs no symlink or target-containment checks.
2. Read a fixed-size prefix. Ignore non-family files. An exact truncated
   family prefix is diagnosed as cut short; arbitrary nonmatching bytes are
   ignored under CAT-32. The signature's line-ending/control bytes make
   common text transformations visibly fail validation; catalog cannot infer
   a wholly destroyed signature belonged to Gyldan.
3. Validate the common envelope using CAT-70, then give the bounded kind-header
   bytes to the supplied kind-owner reader under CAT-23/24. Retain its lifetime,
   recorded closed-content CRC-32C and named validation results. Group files
   whose common headers pass by database UUID and unit UUID. Record damaged
   or unsupported common headers at folder level under CAT-43; do not invent
   ownership from an untrusted header. Read no journal records or segment
   bodies and make no claim to verify recorded content checksums here.
4. Build a map from file UUID to all observations, retaining duplicates rather
   than choosing one. Compare canonical name, physical identity, role/owner
   cardinality and mutable-file link count. Two paths to the same object are
   still two names; a copied object with a duplicated UUID is also a defect.
   Discount provider-recognized temporary hard links when evaluating the
   mutable-file duplicate-name rule (CAT-41). Temporary entries remain outside
   membership; fixtures distinguish a staging link from another real name.
5. Build the handle index from valid headers, keyed by logical database UUID
   and owning handle UUID. Compare parent lists from every file of one handle.
   Preserve all disagreeing lists as `parent_list_conflict`; there is no
   selected ancestry for that handle. Identify the root handle by the unique
   root-handle journal role and check empty root parents and one parent for
   each first-build child. Report unsupported counts and repeated entries.
6. Resolve each parent in that database's handle index, not the file index.
   If only another database contains the target handle, report a foreign
   parent; if none does, report a missing parent. Never search another folder
   to complete the graph. Use three-color DFS, or an equivalent iterative
   algorithm, to report self-parenting and indirect cycles with the involved
   handle IDs and supporting file IDs. Valid root-handle/database UUID
   equality adds no edge: an empty root list remains empty.
7. Return the inventory of file UUIDs and database/unit ownership, with entries
   and problems in stable order by database ID, unit ID, file ID, raw
   filename and problem code. Hash-container iteration never defines output.

Time scales with directory entries, common/kind-header bytes and `E` distinct
handle-parent edges, plus stable output sorting; inventory memory is
`O(F + U + E)` for `F` observed files and `U` handles. Repeated ancestry in
each file is validated while reading its header. This cost is incurred on every database open and can
grow as its directory gains files. The scan does not grow with journal record
history or segment body size when the entries and headers are unchanged.
`databases()` and `scan()` supply the same full observation. A selected name
cannot end discovery early or suppress unrelated database/folder diagnostics.
Names and conventions remain useful for selection and later exact lookup;
they do not exclude differently named candidates from the initial scan.

Catalog does not classify a file as an orphan merely because no other file
names it. Role cardinality governs duplicate roles; handle ancestry governs
parent resolution. A header can declare a child whose creation record never
committed, or a committed child's files may all be missing. Shared checks
those cases against journal records; header inventory alone proves neither.

`Completeness` reports whether observed headers are sound, handle parent
lists are consistent and supported, referenced parent handles resolve in
the same logical database, unique roles are unambiguous, and the handle
graph has no cycle. Name mismatch may coexist with a structurally complete
observation. Unknown/damaged metadata and ancestry conflicts remain named
diagnostics. File-UUID uniqueness is checked in the file domain; it is not a
global ban on equal bytes in database and handle identity fields.

A duplicate unique role is reported with all competing files, and the control
object supplies none as the file of that role (CAT-44). A selector or exact
filename cannot choose around that conflict. Catalog retains the observations
without selecting by name, time, UUID or newer-looking state. Any required
recovery decision remains shared's work; inventory does not inspect control
bodies or resolve a conflicting role through them.

### Concurrent folder changes

One scan is an observation, not an atomic transaction across all files.
Opened-handle identity prevents a path replacement from changing the bytes
already being inspected. A file removed between listing and header read is
omitted, and a replacement at that point is read as the file now there
(CAT-38). Neither is called a damaged header. An actual inability to open or
read a present candidate remains an I/O error under CAT-5. Newly published
files may appear in a later observation; this does not make a scan an atomic
directory snapshot. The result records the files actually observed and their
diagnostics, never invented stability. Shared supplies exclusion required for
repair/rebuild. Catalog does not take a writer lock merely to inventory a
directory while normal writers create files.

### Names, selection and lookup after inventory

The selected first-build grammar in API.md uses `.jrnl` for journals and `.gyldan`
for mapped files. Every newly created related database file starts with the
same caller-supplied database stem:

| File role | Proposed filename |
| --- | --- |
| Root-handle journal | `<stem>.jrnl` |
| Child-handle journal | `<stem>.u<unit32>.jrnl` |
| Unit mapped root | `<stem>.u<unit32>.w<set32>.root.gyldan` |
| Segment | `<stem>.u<unit32>.w<set32>.s<segment16>.gyldan` |

`unit` is the persisted unit UUID. `set` identifies one working-copy set,
shared by every creator of that set and renewed when a rebuild prepares a
replacement. `segment` is the kind owner's logical segment number. UUIDs
use one canonical lowercase spelling, and segment numbers one canonical
numeric spelling; names never rely on case to distinguish files. A stem is
validated as a filename component. Root and child journal roles are checked
from headers, so a dotted stem cannot turn a child journal into a database
entry point. Name collisions are refused, not resolved by selecting a file.

The naming context supplies the stem and coordinates. The proposed common
header extensions retain opaque working-set and logical-place values for
mapped files; catalog need not interpret their model meaning. Creation
collaborators must agree these values before generating a name, satisfying
CAT-54 even when they independently generate prospective file UUIDs. A
rebuild uses another set value, allowing its files beside the old files.
The active-set selection and publication protocol still needs its own
validation under MAP-62; a higher or newer-looking suffix is not authority.

The root journal filename supplies the database's symbolic name. Other
files carry that stem by creation convention, while header UUIDs and
relationships decide membership. A scan still finds members with changed
prefixes and reports inconsistencies; it never admits foreign files merely
because their prefix matches. This proposal adds no live-rename operation
or secondary name registry. Existing lock identities remain governed by
CAT-61/66/67, not by the user-facing selection string.

An expected family file with a damaged signature is reported as an invalid
expected file by exact lookup. It is not silently treated as an unrelated
file. A general folder scan cannot identify arbitrary destroyed magic without
such an expectation; the CAT-32 ignore rule still applies there.

After inventory, a selector identifies the root-handle journal by its observed
symbolic stem or filename, and the validated header identifies the database
UUID. Membership then comes from all matching headers in the inventory, not
from a filename prefix. Duplicate roots for that database remain a conflict.
Without a selector the inventory must establish exactly one selectable
database; directory order supplies no default.

The open retains an index of observed file UUIDs, database/unit ownership,
roles, names and kind-provided coordinates. Exact known-file lookup can then
use that observation or the agreed naming convention, followed by header and
physical-identity revalidation. For mapped files, the inventory can associate
unit, working-set identity and logical segment number with its file UUID and
observed name. Catalog owns naming; the kind owner validates coordinate and
active-set meaning. A renamed member remains in the inventory and retains its
name-mismatch diagnostic rather than becoming absent through a generated path.

Opening cost includes the full directory/header scan. A token, previous
inventory, cached index or known root-journal
filename cannot replace the new open's complete scan. Exact lookup avoids
repeating discovery for every access within an already inventoried open; it
does not exempt that open from CAT-39. Discovering files created subsequently
and selecting working-copy sets remain owner protocols, not a reason to skip
the required initial inventory.

## Creation, locks and independent copies

### Staged creation

Validate common identity, parent-list encoding/agreement, kind-major support and canonical
name before acquiring resources. Call `Folder.create` with the canonical final
name and a callback. The callback appends catalog-encoded header bytes, then
calls the kind owner's initializer at the returned body offset. Nothing under
the final name is visible until the provider has completed content sync and
no-replace publication. The owner must not publish shared state pointing to
that filename until creation reports the required directory durability.

The catalog never replaces an existing final name. A losing concurrent
creator receives `name_taken`; it may open and compare the winner but does not
assume identical names mean identical contents. Callback exceptions or early
I/O failures follow FILES-27's creation rollback contract: the failed creation
leaves no real-name file. Catalog preserves the provider error rather than
inventing a weaker successful-publication or namespace-outcome contract.
FILES-27 also defines creation followed by cleanup failure. Both causes and
the provider's observed namespace facts propagate intact; catalog neither
deletes a surviving file nor converts uncertainty into success. This contract
is settled; its provider implementation remains an integration check.

Catalog lists only staging leftovers proven to belong to the requested unit,
under the caller's unit writer lock and with proof that their creator is no
longer active (CAT-65). Unproven candidates remain untouched and unlisted;
elapsed age alone proves nothing. Shared owns removal. CAT-4 gives catalog
reporting and naming responsibilities, never database-file deletion.

### Lock naming

Use a deterministic lock basename derived from database UUID, `UnitId` and
a named `LockPurpose` (writer, maintenance or seal job).
Administrative database operations use a separate named administrative owner.
Lock files are operational coordination artifacts outside family membership;
they never masquerade as journals, segments or root files. Physical folder
identity isolates equal lock basenames in independent copied folders.

Every purpose uses the same gyldan-files lock primitive. The purpose separates
activities, not OS mechanisms. Shared/mapped own a documented acquisition
order; the seal-job lock must not accidentally serialize all independent unit
writers or hold their writer locks during durable body sync.

The coordinated hierarchy is explicit: a copy, rebuild or activation first
obtains all affected writer locks in sorted `(database, owner)` order, then
obtains their seal-job/maintenance locks in that same order. Every acquisition
is nonwaiting; on any refusal the operation releases everything it acquired
and retries later or returns the named busy result. The activity holds seal
exclusion through inspection of closure metadata, copying and the final
activation boundary, so a background sealer cannot change the source or old
incarnation during those operations. A sealer takes only its seal-job lock
and never requests a writer lock. An ordinary commit takes its unit writer
lock and no seal-job lock. A maintenance purpose is not an alternative lock
that fails to exclude seal jobs: its protocol must also hold the affected
seal-job locks, or use the very same lock identity. This prevents a hidden
writer/sealer inversion while permitting normal commits during slow seals.

The extension from `lock_file_of(DatabaseId)` to owner/purpose arguments is
required by SHR-60/SHR-62. Shared obtains the actual gyldan-files lock and
orders multiple owner locks by UUID for merge. Catalog neither acquires these
locks implicitly nor defines model transaction scope.

### Independent copy

CAT-34 and CAT-62 permit an ordinary copy of the database directory, made
outside Gyldan, to retain every persisted database, unit and file UUID.
Opening the copy uses normal validation and recovery; it does not require
adoption, a new database UUID, a mutable-file ID map or common-header rewrites.
An optional copy helper cannot become a prerequisite for opening such a copy.

Persisted UUIDs group logical files and retain their recorded relationships.
The original and copied directory are separate database instances even when
all those values match. Catalogue observations remain folder-scoped; no
lookup completes one folder's database from another folder's files.

Public handle equality and database-membership checks must also distinguish
these instances. Runtime identity may be ephemeral, but its representation,
lifetime and behaviour across repeated opens remain to be specified. A new
persisted UUID is not a substitute for that runtime contract.

Persisted journal positions remain unchanged in copied descriptors. Their
owner validates them against the copy's local journal when opening. Live
cursors, prepared tickets and mapped pointers retain their original runtime
and physical bindings and cannot be transferred to the copy merely because
UUIDs match. Matching stored identity does not prove that two diverged copies
have matching journal contents.

Tests copy a complete file set without changing UUIDs, observe both folders
independently and ensure ordinary opening requires no identity-rewriting
step. Runtime equality and cross-instance reference tests belong to core,
shared and their Python counterparts once the runtime identity contract is
specified.

Repair is distinct from independent copying. Rebuilding a damaged closed
segment preserves or replaces physical file identity according to the kind
owner's replacement contract. Handle-parent metadata names no segment file
and remains unchanged by the repair. Shared owns the decision and protocol:
prepare a replacement, supersede the old control incarnation, remove the
damaged canonical entry, publish an exact replacement with no-replace create,
and activate a new root last. A crash in the gap leaves a missing segment that
remains rebuildable. Writer and seal-job/maintenance exclusion is held through
this protocol; a sealer cannot resume against the superseded physical file.
Catalog supplies validated identities and names; shared performs any removal
through its own file capability. Existing readers retain their old
handles and receive the superseded signal rather than being silently remapped.

## Internal structure and failure behavior

| Header/module | Responsibility |
| --- | --- |
| `identity.h` | Semantic database/file/handle IDs, kind/role values and parent-list values. |
| `header_codec.h` | Bounds-checked canonical encoding/parsing and layout values. |
| `kind_readers.h` | Owner-supplied header reader contract, registration value and generic observations. |
| `names.h` | Shared-stem filename convention, role names and exact lookup after inventory. |
| `observation.h` | Immutable file/database observations and named diagnostics. |
| `handle_graph.h` | Per-handle ancestry agreement, same-database parent resolution, cycles and completeness. |
| `catalog.h` | Folder-parametrized discovery, lookup and creation orchestration. |
| `copy_plan.h` | Pure identity mapping and generic copy execution callbacks. |

These are header templates or plain value headers, with substitutable folder,
UUID source, registry and copy collaborators. No platform source or OS call
belongs here. File/resource leases do not escape unfinished parsing. Runtime
observations own strings/bytes; returned views borrow only from those owning
observations and become invalid when the observation is destroyed.

Expected bad input produces named diagnostics with byte offset and file name,
not unchecked native reads. I/O failures remain distinct from file corruption.
Creation failures preserve provider outcome categories. Allocation failure
does not publish a partially built `DatabaseFiles`; callers receive either a
complete observation or a named operation failure. Catalog never translates
a body-validation failure into a common-header problem it did not observe.

## Requirement coverage and acceptance

| Requirements | Design and acceptance check |
| --- | --- |
| CAT-1, CAT-2, CAT-3, CAT-4 | Compile against MemoryFolder and supplied readers with no model/journal/mapped dependency; counted reads stop at headers; scanning never mutates. |
| CAT-5, CAT-18, CAT-19, CAT-70, CAT-71 | Preserve I/O errors; refuse invalid lengths before variable reads; enforce nil/unused-byte rules, ordered validation and eight-byte header alignment. |
| CAT-10, CAT-11 | Golden byte fixtures for the single prefix/envelope codec, exact signature and offsets; consumers obtain layout rather than duplicate it. |
| CAT-12 | Future minor optional extensions survive parsing; unsupported major is named and never interpreted as usable. |
| CAT-13 | Round-trip logical database/file/owning-handle IDs, role and parent list; diagnose common CRC-32C failures independently of kind-header validation. |
| CAT-14 | Opaque kind header follows common boundary; changing kind seal/end hints cannot invalidate common identity checksum. |
| CAT-15 | Golden encoding independent of native endian/alignment; no raw struct serialization. |
| CAT-16, CAT-23, CAT-24 | Supplied readers report lifetime and closed-content CRC-32C without cross-file comparisons; report unsupported/damaged metadata, preserve MAP-24 and keep body verification in the owner. |
| CAT-20, CAT-21, CAT-26 | Three kinds and handle-parent lists; accept empty-root/one-parent child, report self/indirect handle cycles, conflicting/repeated/unsupported lists and foreign parents. |
| CAT-30, CAT-31 | Multiple catalogs and databases in one MemoryFolder; no process-global cache contamination. |
| CAT-32, CAT-33 | Unrelated bytes ignored; truncated exact family prefix diagnosed; unsupported family files reported and unusable. |
| CAT-34 | Equal database/file IDs in two folders stay independent; tokens and physical identities cannot cross folders. |
| CAT-35, CAT-36 | Published family headers alone determine membership in `.gyldan`; selection strings/root contents cannot hide or add members. |
| CAT-37, CAT-38, CAT-39 | Every open scans all candidate headers before selection; temporary files excluded; removed entries omitted and replacements read as present, with no fabricated snapshot guarantee. |
| CAT-17, CAT-40 | File-UUID inventory records logical database/handle ownership and ancestry; accept root UnitId equal to DatabaseId without a cross-domain duplicate error. |
| CAT-22, CAT-44 | Unique-role conflicts name every competing file and provide none as the selected role; no filename/selector bypass. |
| CAT-41 | Fixtures individually provoke missing/foreign parent, conflicting parent lists, duplicate file UUID, role conflict, name mismatch, mutable extra hard link and ancestry cycle, without unrelated false reports. |
| CAT-42 | Completeness matrix covers sound, missing, duplicate, unknown, cycle and warning-only sets. |
| CAT-25, CAT-50, CAT-51, CAT-55, CAT-56 | Root-journal role and stem selection, shared-stem creation, distinct extensions, exact-coordinate lookup, and header-authoritative discovery after renaming; duplicate roots never become independent choices. |
| CAT-52 | Directory-only, symbolic-stem and root-journal opens all produce the same full metadata inventory before applying their selection; no early return after finding the named file. |
| CAT-53 | Lowercase generated names; uppercase/Unicode/raw spelling never case-folded; case-insensitive filesystems cannot collapse two generated distinct names. |
| CAT-60 | Failure injected at every header/body/sync/install/directory-sync point; no half-written final, name race has one winner, late durability uncertainty is reported. |
| CAT-61 | Distinct owner lock names in one database; same names in copied folders do not share locks; actual lock behavior belongs to files tests. |
| CAT-62 | Open an ordinary copied folder with every persisted UUID unchanged; keep observations separate and require no identity-adoption pass. Normal validation still diagnoses incomplete or damaged files. |
| CAT-63 | Names identify entries in the selected folder; opens follow ordinary filesystem resolution, and physical identity is checked independently. |
| CAT-65, CAT-66, CAT-67 | Unit-qualified leftovers are reported without removal; permanent unit/open lock names are distinct and excluded from the inventory. |

Pure codec tests include every truncation boundary, length overflow,
misalignment, unknown extension, checksum fault and resource limit. Fuzzing is
useful for the bounded parser but does not replace golden-format tests. The
MemoryFolder suite injects partial writes, failed syncs and interrupted staged
creation. A smaller disk suite repeats naming, physical identity/link count,
ordinary filesystem link resolution and concurrent no-replace creation on all three target
systems. No runtime test has been executed by this documentation task.

Opening integration tests count candidate-file and header reads for all three
selection routes: directory-only, symbolic stem and root-journal filename.
Place renamed members, a second database, a malformed family header, unrelated
files and excluded temporary files in the same directory. Each route must
complete the same candidate inventory and retain the same diagnostics before
selection. Reopen after adding a file and prove that a cached observation does
not suppress the new scan. Increasing entries and header bytes increases scan
work; increasing journal records or segment body sizes alone does not increase
catalogue reads. Count supplied kind-reader calls and verify that their bounded
metadata results appear beside every file's database/unit ownership.

Provider integration verifies that the journal and mapped readers report
facts from their own headers and that catalogue observations never rewrite
common metadata. Exercise segment sealing interruptions and invalid seals;
MAP-24 remains the authority for reporting unsealed state. Report recorded
CRC-32C values here and verify actual bodies in mapped.

Ancestry fixtures use several files per handle and prove that their lists
agree before returning an agreed handle view. Accept both root-ID choices:
the same UUID as the logical database and a distinct handle UUID. A child
has exactly one parent in that database. Reject self-parenting, an indirect
three-handle cycle, missing and foreign parents, duplicated parent entries,
unsupported multiple-parent inheritance and disagreement between a handle's
journal and segment headers. A matching file UUID cannot satisfy a parent
lookup. Directory copies keep all identities and parent lists unchanged but
have separate runtime observations.

Precreate a segment before it contains objects, then place both forward and
backward same-handle object references in its body. Its fixed ancestry remains
valid and the catalogue adds no object or file edges. Creating another file
for that handle copies the established parent list; attempting to change
that list after naming is rejected. This proves parent metadata is available
at file creation without waiting for object placement or segment sealing.

## Implementation sequence and completion

1. Agree common length/checksum domains, handle ownership, parent-list representation
   and owner-reader signatures with files, journal and mapped.
   Produce golden codec fixtures before any consumer persists the format.
2. Implement pure semantic values, names, bounded codecs and owner-reader tests.
3. Implement handle-graph observations over MemoryFolder; test every named problem,
   output ordering and two-folder isolation.
4. Implement staged creation and copy planning against injected failures;
   integrate exact physical identity and link-count checks from files.
5. Add disk conformance cases and provider/consumer format round trips. Shared
   exercises unit locks, copy validation and every opening selector through
   the required full scan.
6. Build indexes over the completed inventory for exact file lookup during
   that open. Verify revalidation of names, identities and kind coordinates;
   a later open must build a fresh inventory regardless of these indexes.

Completion requires all CAT requirements covered by tests, a shared golden
header fixture consumed by journal/mapped, real-platform identity/create
checks, and explicit dispositions for the integration gates below. Fast
syntax-aware source checks inspect every platform-independent source file for
braced control bodies, semantic public quantity types and prohibited
conditional compilation; generated bindings and external libraries are not
claimed as migrated by this repository.

## Rationale, interpretations and remaining decisions

Header role/owner, physical identity and link count answer different questions:
which database role a file declares, which underlying object an open handle
refers to, and whether other names can mutate that object. Catalog checks all
three; a path match or matching UUID alone is insufficient. RAII closes every
acquired handle on failure, while explicit late-sync uncertainty preserves the
distinction between a complete visible file and a durably published name.

Every open inventories folder entries and headers to find renamed files,
duplicate identities and additional databases before selecting a database.
This cost grows with the directory and its headers. Once that inventory
exists, exact validated lookup avoids repeating it for each later file access.
The required scan is metadata work; it does not replay journal records or
verify full bodies. The
[shared design rationale](../../dev-docs/DESIGN_RATIONALE.md) relates these
identity and discovery guarantees to recovery.

| Item | Status, owner and closing check |
| --- | --- |
| Lifetime reporting | CAT-23/24: shared supplies kind-owner readers; catalogue reports their observations without interpreting private formats or adding closure metadata. |
| Established handle ancestry | CAT-13/17/21/26/64: every file repeats the owning handle's fixed direct-parent list. No file/object dependency completion or mutable receipt scheme is required. |
| Parent graph versus stored objects | Cycle detection is over handles only. Segment forward/backward object references do not add common-header edges or constrain catalog creation. |
| Closed digest versus header-only inspection | Report the kind owner's recorded CRC-32C here and verify body bytes in that owner; there is no parent-entry checksum comparison. |
| Opening inventory | Settled by CAT-39/52: every open scans directory/header metadata, including named selection. Cost scales with entries and header bytes; direct names or cached observations do not bypass it. |
| Cold segment-number lookup | Proposed names use stem, unit, working-set identity and logical segment number. Validate these coordinates against headers and the active set; do not derive lookup names from independently random file UUIDs. |
| Database identity on copy | All stored UUIDs are retained. CAT-34/62 separate folder instances; CORE-28 requires runtime distinction, with token representation and lifetime still open. |
| Copy opening | A folder copied outside Gyldan opens through normal validation/recovery; an optional copy helper does not authorize mandatory reidentification. |
| Per-unit locks and root roles | Provider-owned proposed API additions reconcile older singleton signatures with independent-unit requirements; shared owns integration tests. |

Database-family lineage and spanning folders remain deferred exactly as in
the requirements. Multiple-parent inheritance is also deferred; parent-list
order currently assigns no inheritance or merge precedence. Catalog does not add reclamation, automatic repair,
body-format interpretation or a hidden authoritative manifest.

### Relationship ownership

Catalogue relationships describe handle ancestry. File integrity uses each
file's UUID, common CRC-32C, role cardinality and kind-owned lifetime/content
checks. Parent entries contain no file checksum and do not require incoming
references from other files.

JRN-11's previous-file UUID is a private journal-chain field. Shared owns
committed child creation and cross-handle journal-history checks. These
relationships retain their own validation and are never interpreted as
parent-handle entries or a catalogue-wide file graph.
