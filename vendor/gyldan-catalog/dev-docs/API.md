# Catalog API contract

Selected 16 November 2026, before implementation. This document selects names,
types and operation boundaries; [COMMON_HEADER.md](COMMON_HEADER.md) selects
the byte layout. These supersede the earlier illustrative signatures and
format proposals in REQUIREMENTS/DESIGN. Requirements remain authoritative.
The implementation is now in `include/gyldan/catalog`; see [VALIDATION.md](VALIDATION.md)
for actual test results and the provider portability fixes.

## Responsibility and dependencies

Namespace: `gyldan::catalog`. Production dependencies: base and files only.
Catalog owns the common codec, portable generated names, immutable scan
observations and relationship validation. It contains no OS calls, platform
headers, `std::filesystem` operations, mapping, locks, replay, repair or file
deletion. Header-only templates bind to disk or memory through files.

Retain the probe's family signature, first-24-byte discriminator offsets,
big-endian codec approach, explicit validation outcomes and exact staging-name
recognition principle. Its old native layouts, fixed singleton names,
handle-journals side file, recovery code and deletion helpers are not catalog
APIs. The new envelope is not declared binary-compatible with probe files.

## Public semantic values

- `DatabaseId`, `UnitId`, `FileId`, `WorkingSetId`: distinct nonnil wrappers over
  base::Uuid; `from_uuid(base::Uuid)`, `uuid()`, equality and canonical UUID-byte
  ordering. No implicit cross-domain conversion. Optional values represent
  absence; equality between database/root-unit UUID bytes is legal.
- `MajorVersion`, `MinorVersion`, `SegmentNumber`: typed unsigned numbers using
  base TypedNumber/NumberAccess. Their wire widths are 16, 16 and 64 bits.
  Public counts/positions use base::ByteCount/ByteOffset or catalog's named
  `ParentCount`, `EntryIndex`, `RoleCode` and `ExtensionType` as appropriate.
- `FileKind`: exactly eight bytes, equality and byte ordering. Named factories
  `journal()`, `segment()`, `root()` produce the codes in COMMON_HEADER.md.
  `from_bytes(KindBytes)` supports registry entries and bounded decoding.
- `FormatVersion { MajorVersion major; MinorVersion minor; }`.
- `FileRole`: root_journal, unit_journal, unit_root, unit_segment, with the
  numeric codes/cardinalities fixed in COMMON_HEADER.md. Runtime metadata is
  represented by typed values, not public bare integer getters.
- `Coordinates`: tagged `none()`, `root(WorkingSetId)`, or
  `segment(WorkingSetId, SegmentNumber)`. It never carries a native path.
- `Extension`: type, opaque base::Bytes value; flags are zero in format 1.
  `CommonVersion::current()` is envelope 1.0; format evolution is explicit.
- `GeneratedName`: catalog-owned portable ASCII basename, `text()` returning
  std::string_view. It is converted once to files::FileName through the selected
  access adapter; pure naming needs no native-path constructor or platform API.

`stem_of(CommonHeader, string_view)` and `stem_of(CommonHeader, FileName)`
return an optional naming hint only when the complete `name_of` rendering for
that typed header matches the observed name. Renamed files remain valid members;
this helper neither parses another component's names nor changes header identity.

`CommonHeader` is an owning runtime value with these fields:

```cpp
struct CommonHeader {
    FileKind kind;
    FormatVersion version;
    CommonVersion common_version;
    DatabaseId database;
    FileId file;
    UnitId unit;
    FileRole role;
    Coordinates coordinates;
    std::vector<UnitId> parents;
    std::vector<Extension> extensions;
};
```

It is not a mapped layout. A decoder retains the original bounded parent
list so duplicates/order/count problems can be reported. Relationship
comparison uses its normalized set; a conflicting list is never silently
chosen. Encoding requires a sorted, duplicate-free list. The pure codec can
round-trip canonical multi-parent lists; creation policy refuses more than one
parent in this first build. Nonnil raw UUIDs are wrapped only after checksum
and ordered validation, never before those checks determine the first fault.

## Pure header codec

`ByteRange { base::ByteOffset from; base::ByteCount count; }` uses half-open
extents. `HeaderLayout { ByteRange common; ByteRange kind; base::ByteOffset body; }`.
Common starts at zero; kind starts at common length; body is total length.

```cpp
enum class HeaderCheck {
    good, not_ours, cut_short, unknown_kind, unknown_major, bad_length,
    bad_checksum, nil_identity, unused_not_zero, bad_extension,
    unknown_role, bad_role
};
struct HeaderRead {
    HeaderCheck check;
    std::optional<HeaderDetail> detail;
    std::optional<CommonHeader> header;
    std::optional<HeaderLayout> layout;
};
struct EncodedHeader { base::Bytes bytes; HeaderLayout layout; };

base::ByteCount fixed_prefix_size() noexcept;     // 32
base::ByteCount smallest_common_header() noexcept; // 104
base::ByteCount largest_header() noexcept;       // 65536
HeaderRead read_header(base::ByteView, const KindRegistry&);
EncodedHeader encode_header(const CommonHeader&, base::ByteView kind_header,
                            const KindRegistry&);
```

`HeaderDetail` has `HeaderField field`, optional base::ByteOffset `offset`,
optional typed `ParentIndex parent`, optional `VersionDomain version` and
optional `ExtensionFault extension`. VersionDomain is kind/common. HeaderField
selects signature, kind, kind_major, common_major, total_length, common_length,
database_id, file_id, unit_id, role, role_payload, parent_count, parent,
extension_length, extension, reserved, padding or working_set. ExtensionFault
selects cut_short, bad_length, invalid_type, duplicate_type, noncanonical_order,
unsupported_flags or nonzero_padding. Optional fields are populated only when
valid for the reported stage;
only good supplies a trusted header/layout. Recoverable malformed bytes are
results, not exception messages. Allocation failure remains allocation failure.
The encoder throws `InvalidHeaderArgument` with a named `HeaderArgumentFault`
for invalid producer values. Neither codec calls a kind reader or touches I/O.

COMMON_HEADER.md defines exact precedence, bounds, CRC domain, minor-version
behavior and role payloads. A supplied kind header must already be eight-byte
aligned and is copied unchanged; it is not included in the common CRC.

## Kind registry and bounded readers

The registry is an owned value, never a process-global singleton. Each
`KindDescriptor` identifies a kind, supported kind-major version and minimum/
maximum kind-header size. Register more than one major explicitly if needed.
Descriptors also identify legal initial roles. Duplicate kind-major entries
are refused as `RegistryFault::duplicate_registration`.

```cpp
enum class Lifetime { written, closed };
enum class KindCheck { good, damaged, unsupported };
struct KindMetadata {
    KindCheck check;
    std::optional<KindProblem> problem;
    std::optional<Lifetime> lifetime;
    std::optional<base::Checksum32> closed_contents;
};
using KindReader = std::function<KindMetadata(const CommonHeader&, base::ByteView)>;
class KindReaders {
public:
    void add(KindDescriptor); // known format, reader unavailable: named unsupported observation
    void add(KindDescriptor, KindReader);
    const KindRegistry& registry() const noexcept;
};
```

`KindProblem` contains `KindIssue issue`, optional typed `KindDiagnosticCode
owner_code` and optional base::ByteOffset `offset` relative to the kind header.
KindIssue selects bad_length, bad_checksum, unsupported_version, invalid_value,
missing_reader or other_damage. The owner code is opaque and is never parsed
as message text; no concrete journal/mapped error type enters catalog.
The registry/reader set is copied or moved into a catalog and is immutable
thereafter. The named KindReader is the one callback-erasure boundary.
Two catalogs may have different readers without interfering.
Minor versions are not filtered out by a supported-minor list: older/newer
minors must obey CAT-12. Descriptor bounds describe the registered major's
framing, not an exact current-minor byte count that forbids later additions.

Shared supplies readers implemented by the kind owners. A callback receives
exactly the kind-header span, no File, Folder, path or body reader. It cannot
seek through a catalog-provided handle. It must not perform external I/O or
mutate catalog/files through captured state. Unexpected callback exceptions
propagate; I/O exceptions are never reclassified as header damage.

For good, lifetime must be present. Closed requires a recorded checksum,
including a valid zero checksum; written has no closed_contents. Invalid
callback combinations raise `ReaderContractError` and are not a corrupt-file
observation. Damaged/unsupported results preserve named metadata diagnostics
and supply no invented lifetime/digest. Journal/root readers report written;
the segment reader reports closed only for a valid seal. An invalid seal is
reported as written/unsealed under MAP-24. Catalog never verifies body CRCs.

## Generic files access

The single traits parameter exposes:

```cpp
Traits::folder                 // satisfies files::Folder
Traits::file_access            // FileAccess<folder> or a substitutable adapter
```

`file_access` bridges catalog to files without defining a competing OS layer.
Its selected operations are:

```cpp
Access::open_read(folder&, const files::FileName&) -> OpenedFile<folder::file>;
Access::identity_of_name(folder&, const files::FileName&) -> files::PhysicalFile;
Access::identity_of_temporary(folder&, const files::TemporaryName&) -> files::PhysicalFile;
Access::open_temporary(folder&, const files::TemporaryName&) -> folder::file; // read-only
Access::compare_names(const files::FileName&, const files::FileName&) -> std::strong_ordering;
Access::name_from_ascii(std::string_view) -> files::FileName;
Access::ascii_name(const files::FileName&) -> std::optional<std::string>;
```

OpenedFile owns a read handle plus its `PhysicalFile` and name count obtained
from that same open object, as required by FILES-14/24. It is movable, not
copyable. It exposes its file for bounded reads and closes without throwing.
Read-only catalog observation never requests a write-capable OS handle merely
to read a protected file. A path-only stat racing an independent open is not
a substitute for the captured identity. Name comparison is exact native
ordinal order; no case-folding or Unicode normalization. ASCII conversion
fails without inventing another spelling for an arbitrary native name.

The adapter uses only gyldan-files. It forwards the implemented provider API,
including metadata-only temporary identity and forced-read-only temporary opens.
Ordinary Files filename resolution applies; catalog performs no symlink checks.
If a capability is unavailable, report that
binding gap; do not add filesystem/OS calls to catalog to bypass it.

Listing, staged creation and staging-name classification remain the existing
Folder operations. Actual IoError and compound creation/cleanup exceptions
propagate intact. Only files::NotFound from a listed name disappearing is
omitted from a scan under CAT-38; permission failures are never missing.

## Scan observations and selection

`KnownFile` owns CommonHeader, HeaderLayout, observed FileName, captured physical
identity/name count, the common bytes or their exact comparison representation,
and KindMetadata. It owns no live file/mapping. It retains names even when
misnamed; prefixes never determine membership.

`Problem` has a ProblemKind and owning lists of all involved file/unit IDs,
observed names and relevant header/kind details. Select the following kinds:
damaged_header, unknown_kind, unknown_major, unknown_role, invalid_role,
kind_metadata_damaged, kind_metadata_unsupported, missing_kind_reader,
duplicate_file_id, missing_parent_handle, foreign_parent_handle,
parent_list_conflict, repeated_parent, noncanonical_parent_order,
unsupported_parent_count, self_parent, parent_cycle, missing_root_journal,
role_conflict, role_owner_mismatch, coordinate_conflict, name_mismatch,
invalid_database_stem, second_name_on_written_file. Problems report facts;
they authorize no recovery/deletion. Supporting observations are retained.

```cpp
enum class Completeness { complete, incomplete };
class DatabaseFiles {
public:
    DatabaseId database() const noexcept;
    DatabaseInfo info() const;
    std::span<const UnitId> units() const noexcept;
    ParentObservation parents_of(UnitId) const;
    std::span<const KnownFile> files() const noexcept;
    std::vector<KnownFile> files_of(UnitId) const;
    std::optional<KnownFile> root_journal() const;
    std::optional<KnownFile> root(UnitId) const;
    std::vector<KnownFile> journals(UnitId) const;
    std::vector<KnownFile> segments(UnitId) const;
    std::optional<KnownFile> find(FileId) const;
    std::span<const Problem> problems() const noexcept;
    Completeness completeness() const noexcept;
};
class Inventory {
public:
    std::span<const DatabaseFiles> databases() const noexcept;
    const DatabaseFiles* database(DatabaseId) const noexcept;
    std::span<const Problem> unassigned() const noexcept;
    Selection select(const DatabaseSelector&) const;
};
```

DatabaseInfo contains database ID, optional stem/root-journal name and its
problems. ParentObservation distinguishes unknown_unit, agreed and conflicted;
it retains all observed lists/supporting files, never a guessed parent.
Find returns no chosen file for a duplicated FileId; role accessors likewise
return none for conflicts. All competing observations remain in files().

Inventory is an owning immutable observation. Accessor views remain valid
while its owning inventory/database value lives. Copies are detached values;
folder changes never mutate old results. Sort observations by database UUID,
unit UUID, file UUID, exact native filename. Sort problems by kind followed
by the sorted participating IDs/names; never use hash iteration or timestamps.
Each inventory also retains a private runtime observation scope belonging to
its catalog instance. lookup/admin operations reject an inventory from another
catalog, even for equal persisted UUIDs or another open of the same folder,
with `InvalidObservation::wrong_catalog`. This needs no global registry or
persisted identity. Metadata remains readable after its catalog is destroyed;
it is not a live database identity token for core/shared.

DatabaseSelector factories: only_database(), by_id(DatabaseId),
by_stem(DatabaseStem), by_root_journal(FileName). Selection holds a named
state `selected`, `not_found`, `ambiguous`, `conflicted` or
`invalid_entry_point`, plus an optional selected DatabaseId and diagnostics.
It never contains a pointer into a temporary inventory.

Directory-only selection requires exactly one observed database and its
unambiguous root journal. Damaged/unassigned family candidates make implicit
selection conflicted rather than silently selecting around unknown membership.
More than one observed database is ambiguous, including incomplete groups.
An explicit selector operates on the full inventory, preserving diagnostics
for all other groups and folder-level failures. A selector cannot choose a
winner among duplicate roots or conflicting unique roles. Selected identifies
an observation, not permission to use an incomplete/damaged database; shared
decides whether it may open/recover it. Missing parents and other problems
remain visible even when a database can be identified unambiguously.

Structural completeness requires valid supported metadata, unique file IDs,
unambiguous required/unique roles, supported consistent ancestry and parent
resolution without cycles/foreign parents. A name mismatch alone does not
make an otherwise structurally complete set incomplete. Catalog does not
invent a missing child whose existence appears only in model journal records.

## Catalog operations

```cpp
template<class Traits>
class Catalog {
public:
    using folder = typename Traits::folder;
    using file = typename folder::file;
    explicit Catalog(folder&, KindReaders);
    Inventory scan() const;
    ScanSelection scan_and_select(const DatabaseSelector&) const;
    LookupResult<file> lookup(const Inventory&, DatabaseId, FileId,
                            LookupPolicy = LookupPolicy::strict) const;
    template<class WriteBody>
    Created create_file(const NamingContext&, const CommonHeader&,
                        base::ByteView kind_header, WriteBody&&);
    template<class Prepare>
    files::ReplacementReport replace_file(const Inventory&, DatabaseId, FileId, Prepare&&);
    std::vector<files::Leftover> leftovers_of(const Inventory&, DatabaseId, UnitId) const;
};
```

Catalog borrows the folder and owns readers; keep both the folder and any
external state captured by callbacks alive. It is noncopyable; construct
independent catalogs explicitly. No operation has process-global state.
It is also nonmovable; its stable observation scope cannot accidentally be
rebound to another folder. Results remain freely copyable/movable values.
Concurrent calls require provider/callback support and caller serialization
where those collaborators require it; immutable results may be read freely.

The result records have these field names:

```cpp
struct Selection {
    SelectionState state;
    std::optional<DatabaseId> database;
    std::vector<Problem> problems;
};
struct ScanSelection { Inventory inventory; Selection selection; };
struct Created {
    files::Creation outcome;
    files::FileName name;
    HeaderLayout layout;
    std::optional<FileId> file;
};
```

ScanSelection owns both Inventory and Selection. scan_and_select invokes
scan exactly once, then selects from that result. Every new database open
uses scan or scan_and_select: a previous inventory and lookup are not opening
shortcuts. The old proposed Catalog::databases/database/unassigned spellings
are replaced by accessors on one Inventory to avoid unrelated implicit scans.

Scan reads a validated fixed prefix then only the bounded remaining header.
It skips provider-recognized temporary names, operational lock names and
the reserved diagnostic `logs` entry (CAT-57),
ignores non-family files, retains unassigned malformed/unsupported headers,
and invokes kind readers only after common validation. It opens no bodies,
takes no locks and changes no files. Proving that a temporary hard link may
be discounted uses metadata identity only; staging contents are never read
by inventory or admitted as members. If the proof is unavailable, do not
invent a discount. The scan is not an atomic directory snapshot.

LookupResult is move-only and distinguishes found, unknown_file, missing,
conflicted, changed and invalid_header. Only found owns OpenedFile and fresh
validated metadata. Reopen the observed name, compare captured physical and
common identity with the observation, and revalidate bounded headers. A
replacement with identical persisted UUIDs but another physical file is
changed; it is not silently accepted. Mutable kind metadata may legitimately
change and is read anew. Duplicate FileId/target role or coordinate conflicts
return conflicted, not a selected file. IoError propagates unchanged.

`LookupPolicy::same_physical_aliases` is an explicit read-only relaxation.
Several observed names for one FileId may be coalesced only if every captured
physical identity and validated common envelope agrees. Lookup reopens every
observed alias read-only, rechecks its physical/common identity and kind metadata,
and retains the original Catalog observation scope. Distinct physical files,
changed aliases and genuine competing roles/coordinates still refuse. Inventory
names and all duplicate/alias diagnostics remain intact; strict is the default.

Unit-root role uniqueness is scoped to `(UnitId, WorkingSetId)`. Old and candidate
working sets may coexist as observations; selecting an active incarnation belongs
to the caller's lineage policy. Different physical roots within one working set
still produce role conflicts, and same-physical aliases retain their diagnostics.

`replace_file` requires a Files ReplaceableFolder and caller-held unit/maintenance
exclusion. It first performs strict scoped lookup and refuses actual multiple
names or bad kind metadata with `ReplacementRefused::reason()` (LookupState).
Its callback receives `(File&, const KnownFile&)` and writes a complete image
using the format owner's public codec. Catalog then checks the bounded envelope,
exact original common bytes, header/layout and good kind metadata before Files
syncs and atomically replaces the expected physical target. The persisted FileId
and coordinates cannot change. Candidate refusal is preserved as the primary of
`files::ReplacementFailed`; no old target is removed before installation and no
installed target is deleted after a failed namespace barrier. See Files'
[staged replacement contract](../../gyldan-files/dev-docs/STAGED_REPLACEMENT_API.md).

`with_temporary_file(naming_context, common_header, callback)` requires Files'
optional TemporaryFolder capability. It verifies the supplied database/unit/
parent identity and derives the target naming hint through Catalog's `name_of`.
It then delegates to Files' owned, unlinked temporary-file operation. The
callback writes the private image and can return moved file/mapping ownership.
Catalog neither publishes a name nor adds a header or durability promise to
this private intermediate. Files' exact TemporaryFileFailed evidence propagates.

leftovers_of is explicit administration, not part of scan. The caller must
hold the unit writer exclusion and establish creator quiescence under CAT-65;
catalog neither guesses from PID/age nor acquires a lock. It filters provider
leftovers by the intended canonical target and, where necessary, valid common
identity to prove the requested database/unit. Unprovable/truncated candidates
are not listed for removal. Catalog removes nothing. Administrative inspection
of an explicitly requested leftover does not turn it into an inventory member.
The supplied same-catalog inventory provides the stem/owner observations;
conflicting or unknown ownership supplies no guessed list of removable files.

## Creation and portable naming

NamingContext contains a DatabaseStem and an established HandleIdentity
(database, unit, immutable direct-parent list). Before resource acquisition,
create_file validates the common header against that identity, enforces the
first-build zero/one-parent policy, validates the registry/role/coordinates,
encodes the bounded header and derives its name. The caller supplies the same
established identity/working-set coordinates to all creators of a handle/set;
catalog has no hidden registry or lock that makes this globally atomic.

It calls Folder::create(final_name, initializer). That initializer appends the
encoded common and supplied kind header, then invokes
`write_body(file&, const HeaderLayout&) -> void`. The file initially contains
exactly those headers. The body callback may allocate to final length and use
bounded writes under the File contract; it does not rewrite the common bytes,
publish/rename/sync the final name or retain the file reference. It may throw.
Files owns staged publication, no-replace naming, sync and cleanup.

Created contains files::Creation outcome, final FileName, HeaderLayout and an
optional created FileId (present only for created). Name_taken never claims
the winner has this attempt's UUID. The initializer may have run before a
concurrent creator won the final name. Catalog does no post-publication reopen
that could turn successful durable creation into an unexplained failed call.
Callback/provider exceptions and compound cleanup errors propagate intact;
catalog performs no compensating deletion and claims no namespace certainty
beyond the provider's reported facts.

DatabaseStem is 1–64 lowercase ASCII letters/digits/underscore/hyphen, starting
and ending with a letter/digit. Reject reserved device stems con/prn/aux/nul,
com1–com9 and lpt1–lpt9 on every platform. This is a portable generated-name
policy, not a restriction on arbitrary observed native filenames. No silent
lowercasing, case-insensitive matching, dots, spaces or path separators.

Canonical UUID coordinates are 32 lowercase hexadecimal digits without
dashes; segment numbers are 16 lowercase hexadecimal digits, zero-padded.

| Role | Final name |
| --- | --- |
| root_journal | `<stem>.jrnl` |
| unit_journal | `<stem>.u<unit32>.jrnl` |
| unit_root | `<stem>.u<unit32>.w<set32>.root.gyldan` |
| unit_segment | `<stem>.u<unit32>.w<set32>.s<segment16>.gyldan` |

`name_of(DatabaseStem, CommonHeader) -> GeneratedName` is pure. File UUID is
not in a logical file's name, so concurrent creators with the same coordinates
collide even if they propose different UUIDs. A renamed member is still found
by its header. The unique root journal supplies the observed stem when its
name is canonical; invalid/missing/conflicting roots retain their problems.
Catalog does not infer membership from generated prefixes or a side file.

Pure lock-name functions:

```cpp
enum class LockPurpose { writer, seal_job, maintenance };
GeneratedName lock_file_of(DatabaseId, UnitId,
                           LockPurpose = LockPurpose::writer);
GeneratedName open_lock_file_of(DatabaseId);
```

Unit names are `.gyldan-<db32>-<unit32>-<purpose>.lock`, with purpose tokens
writer/seal/maintenance. The database-open lock is `.gyldan-<db32>-open.lock`.
They are disjoint, independent of symbolic stems, and never removed/replaced.
Maintenance naming supplies no automatic writer/sealer exclusion: callers
follow the shared/mapped locking protocol. All use the one files primitive;
catalog returns a basename, never a held lock.

## Errors and acceptance before implementation completion

`InvalidHeaderArgument::fault()` reports named invalid identity, parent list,
version, role/coordinates, extension or size reasons. `InvalidName::fault()`
distinguishes empty/too_long/invalid_character/reserved_stem. RegistryError and
ReaderContractError use their named faults. Their messages are constructed
only on failure. I/O, allocation and unexpected callback errors are not
misclassified as content problems or successful observations.

Required fixtures: all COMMON_HEADER byte offsets/CRC examples, major-before-
checksum fault precedence, future-minor optional fields, bounded malicious
lengths, equal database/root-unit UUIDs, ancestry/role/coordinate conflicts,
renamed members, multiple database selectors, copy-folder isolation, disappearing
names versus permission errors, independent kind readers, no body reads/writes,
exact creation bytes, no-replace races and compound provider failures. Run
the same generic code over files memory/disk bindings when available.
Catalog API/layout selection is complete here; integration forwarding and
golden-fixture agreement with journal/mapped remain implementation checks,
not claims that those repositories or gyldan-files have been changed.

The exact exception reason sets are:

| Exception | fault() result and cases |
| --- | --- |
| InvalidHeaderArgument | HeaderArgumentFault: nil_identity, invalid_parent_order, repeated_parent, unknown_kind, unsupported_major, bad_role, bad_coordinates, bad_extension, bad_length, kind_header_unaligned, identity_mismatch, unsupported_parent_count |
| InvalidName | NameFault: empty, too_long, invalid_character, reserved_stem |
| RegistryError | RegistryFault: duplicate_registration, invalid_bounds, invalid_descriptor, empty_reader |
| ReaderContractError | ReaderFault: missing_lifetime, missing_closed_checksum, checksum_for_written, inconsistent_status |
| InvalidObservation | ObservationFault: wrong_catalog |

Each fault accessor is const noexcept. All exceptions derive from
std::logic_error; provider exceptions are unrelated and remain unchanged.
Descriptor-only add deliberately permits a missing reader; an accidentally
empty callable passed to the callable overload raises empty_reader.
The pure codec does not raise unsupported_parent_count for an otherwise
canonical list; that creation-policy refusal belongs to create_file.

## Bounded streaming header probe

probe_header(prefix, registry) exposes the existing pure prefix check to kind
owners. Its result includes a validated, bounded required byte count only on
success. It establishes no trusted identity; read_header validates the complete
common envelope. Mapped uses this public seam without decoding Catalog offsets.
