# gyldan-catalog: requirements

Status: 16 November 2026. Requirements, with proposed interfaces. A signature
marked *proposed* is a starting point, not a decision.
The selected implementation interfaces and wire format are now in
[API.md](API.md) and [COMMON_HEADER.md](COMMON_HEADER.md); they supersede the
illustrative interface section below without changing these requirements.

## Purpose

A gyldan database is a set of files that work together, kept in a folder.
gyldan-catalog answers, for a folder: what databases are here, which files
make up each, how those files relate, and what is missing or inconsistent.

It works from what each file says about itself in a common header at its
front. A root-handle journal's stem supplies a symbolic database name; file
membership is established by headers. It reads only the
front of each file and never changes a file's body.

Every database open starts by scanning the directory and making a catalogue
of its file UUIDs and their database and unit ownership. A symbolic name or
root-journal filename selects from that catalogue; it does not avoid the scan.

## Where it sits

- **Uses:** [gyldan-files](../../gyldan-files/dev-docs/REQUIREMENTS.md) and
  [gyldan-base](../../gyldan-base/dev-docs/REQUIREMENTS.md).
- **Used by:** gyldan-journal and gyldan-mapped, for the common header, and
  gyldan-shared, to open a database. See
  [the repository map](../../dev-docs/repo-map.md).
- **Rules for the code:**
  [C++ coding standards](../../dev-docs/CPP_CODING_STANDARDS.md).

## Requirements

### General

- **CAT-1.** It names no idea of the model.
- **CAT-2.** It can classify and relate every file from the common header
  alone. It does not understand the inside of a journal or a segment.
  It obtains lifetime and closed-content checksums through the kind readers
  of CAT-23, without interpreting their private header formats.
- **CAT-3.** It reaches files only through the `Folder` and `File` concepts of
  gyldan-files, so all of it runs on a folder in memory.
- **CAT-4.** It reports. It does not repair, rebuild or delete a database's
  files; that is for gyldan-shared.
- **CAT-5.** A file or folder the catalogue cannot open or read is an I/O
  error to the caller, as gyldan-files raises it. It is never reported as
  missing, as damaged or as not gyldan's.

### The common header

- **CAT-10.** Every file of a gyldan database starts with the same header,
  defined once, here. No other repository restates it.
- **CAT-11.** The header begins with a fixed part that never changes:
  - a family signature of eight bytes, built so that a file passed through a
    text-mode transfer is recognised as damaged and the file is not taken for
    text;
  - the kind of file, eight characters;
  - a major and a minor version of that kind;
  - the length of the whole header.

  A header that is cut short is caught by its length and its checksum, not by
  the signature.
- **CAT-12.** A reader refuses a major version it does not know. It accepts a
  higher minor version, skipping what it does not understand, and a lower
  one, taking each property that version lacks as absent. A minor version
  only adds: in bytes that earlier versions left zero, or past their end.
- **CAT-13.** After the fixed part the header carries, for every kind:
  - the UUID of the logical database the file belongs to, not an identity
    of the directory containing it;
  - the UUID of the file itself;
  - the UUID of the handle/unit that owns the file;
  - its role among the database's files;
  - a list of the UUIDs of the direct parent handles from which that owning
    handle was forked;
  - a checksum, CRC-32C, of every byte of the header before it: the fixed
    part and this part.
- **CAT-14.** The kind's own header follows, and is defined by the repository
  that owns the kind. The common header's checksum does not cover it, for
  any kind. Its owner protects it and may change it after the file has its
  name.
- **CAT-15.** Every number in the header is big-endian, the fixed byte order
  of gyldan-base, so a header reads the same on every machine. No header
  records a byte order.
- **CAT-16.** A kind reader supplies the CRC-32C checksum recorded for its
  file's closed contents (CAT-23), and the catalogue reports it for that file.
  Verifying actual contents against it remains the kind owner's work.
  Parent-handle entries carry handle UUIDs, not file UUIDs or file checksums;
  the common header defines no separate graph of file dependencies and no
  comparison of a referring file's expected checksum with another file.
- **CAT-17.** The common part also carries the UUID of the unit of the
  database the file belongs to. A unit is a part of a database that is
  written independently of the rest, with its own journal and its own
  writer's lock, and is identified by its handle UUID. The root handle may
  use the logical database UUID as its handle UUID; that equality is valid,
  not a duplicate identity across domains. The catalogue does not know what
  a handle holds.
- **CAT-18.** The format fixes a largest length for a header. A header whose
  stated length is shorter than the smallest header there can be, or longer
  than that largest length, is refused by name as damaged, before anything
  past the fixed part is read.
- **CAT-19.** A header whose database UUID, file UUID, owning handle UUID or
  any parent-handle UUID is nil is refused as damaged. Bytes the format
  leaves unused are written as zero, and a reader
  refuses, as damaged, a header of its own minor version or a lower one in
  which they are not.
- **CAT-70.** A header's checks are made in one order, and the first that
  fails names the result: the signature; long enough to hold the fixed part;
  the kind; the major version; the stated length (CAT-18); long enough to
  hold that length; the checksum; then nil UUIDs and unused bytes (CAT-19).
  So a major version this code does not know is reported as that, whatever
  its checksum.
- **CAT-71.** The length of the fixed part with the common part, and the
  length of the whole header, are multiples of eight bytes, so that what
  follows each is aligned.

### Kinds of file

- **CAT-20.** The kinds are: a journal, a segment, and a root file, which
  holds what is current for one unit's working set. A unit has at most one
  root file per WorkingSetId (CAT-22). Previous and candidate working sets may
  coexist as directory facts; selecting their active incarnation belongs to
  gyldan-mapped's lineage contract and its caller. The journal kind is
  gyldan-journal's, and the segment and root kinds
  are gyldan-mapped's; each owner defines its kind's own header (CAT-14).
  New kinds can be added without changing the fixed part.
- **CAT-21.** The direct-parent graph of handles is acyclic. A handle cannot
  name itself as a parent, and following parents cannot return to the
  starting handle. Every parent is a handle in the same logical database.
  A parent UUID is resolved as a handle UUID, never as a file UUID or a
  database UUID merely because its bytes match. These rules do not impose a
  graph or ordering on files or object pointers between segments.
- **CAT-22.** Each role says whether it is unique per unit, unique per
  database, or may occur several times. That is fixed with the role, so the
  catalogue judges it from common headers alone. A role does not require a
  file to be named by another file's header.
- **CAT-23.** Each kind's owner supplies a read-only function that interprets
  its bounded kind-header bytes and reports the file's lifetime and, when
  closed for good, the CRC-32C checksum recorded for its contents. The
  journal reader belongs to gyldan-journal; the segment and root readers
  belong to gyldan-mapped. gyldan-shared supplies these functions to each
  catalogue instance through a catalogue-owned interface. The catalogue
  gains no dependency on those repositories and uses no global registry.
  It validates common headers, checks relationships and reports the facts;
  the kind owners retain all private-format interpretation and body checks.
- **CAT-24.** A kind reader applies its owner's format and validation rules.
  An invalid segment seal means unsealed, as MAP-24 requires. Other damaged
  or unsupported kind metadata is reported by name, never replaced by a
  guessed lifetime or checksum. An unreadable file remains an I/O error
  (CAT-5). Catalogue reporting reads no file body and changes no file.
- **CAT-25.** A common-header role identifies the journal of the database's
  root handle. It is a journal, distinct from a unit's mapped root file and
  from journals of child handles. A database has one such root journal.
  Two root journals claiming the same database are a named role conflict,
  never two selectable databases. Discovery identifies this role from
  headers without replaying journal records.
- **CAT-26.** Every file of one handle carries the same direct-parent list.
  The root handle has an empty list. In the first build a child handle has
  exactly one direct parent. The header representation is a list now;
  inheritance from multiple parent handles is deferred. Conflicting lists,
  repeated parent entries and a parent count unsupported by the first build
  are reported by name, never resolved by choosing one file. Parent ancestry
  is established when the handle is created and does not change; reparenting
  is not an operation.

### Reading a folder

- **CAT-30.** One catalogue object is one folder. It holds no state shared
  across a process, so any number can be open at once, including two on the
  same folder.
- **CAT-31.** A folder can hold several databases. Files are grouped by the
  database UUID in their headers. The catalogue gives one control object for
  each database, with its symbolic name and root-journal filename when those
  can be established (CAT-55). Damaged or conflicting sets remain reported.
- **CAT-32.** A file that does not start with the family signature is not
  gyldan's and is ignored.
- **CAT-33.** A file of the family with an unknown kind, or a major version
  this code does not know, is reported and not used (CAT-43).
- **CAT-34.** Nothing is ever combined across folders. The same UUIDs found in
  two folders are two copies, each opened on its own. Persisted UUIDs identify
  logical file relationships, not a globally unique runtime database
  instance. Copying the folder preserves those UUIDs; opening the copy does
  not rewrite them to distinguish it from the original.
- **CAT-35.** The files of a database are exactly the eligible files in one folder
  whose headers carry its database UUID, subject to CAT-37 and CAT-57.
  Nothing else lists them: not a root
  file, and not a journal.
- **CAT-36.** That folder is named `.gyldan`.
- **CAT-37.** A file under a temporary name is not one of a database's files.
  It is never included in database membership or counted as a member, and
  its contents are never read by inventory scans. Metadata-only physical
  identity queries may identify a temporary alias for CAT-41.
- **CAT-38.** A file that is removed between the listing of the folder and
  the reading of its header is left out of that reading. It is not an error
  and not a damaged header. A file replaced in that time is read as the file
  now there.
- **CAT-39.** Every database open scans all files in its directory, subject
  to the exclusions of CAT-32, CAT-37 and CAT-57, and produces the catalogue list of
  file UUIDs with their database and unit ownership. This also applies when
  the caller supplies a symbolic name or root-journal filename. The scan
  reads common headers and the bounded kind-header metadata required by
  CAT-23/24; it does not replay journal records or audit whole file bodies.
  Opening therefore scales with directory entries and header bytes. A known
  name, cached inventory or direct-file shortcut never replaces this scan.

### The control object

- **CAT-40.** The control object for a database lists its units and, for each
  unit, its root file, its journals and its segments. Each file is given
  with its UUID, its owning handle/unit, that handle's direct parents, its
  role, and its lifetime and optional recorded closed-content CRC-32C from
  the kind reader (CAT-23). Inconsistent ancestry remains a named problem.
- **CAT-41.** It states every problem it finds as a fact, each with a named
  kind:
  - a parent handle is named and no file of that handle is found in the
    same logical database;
  - two files have the same file UUID;
  - files of one handle disagree about its direct-parent list;
  - a parent handle can be found only in another logical database;
  - a parent list repeats a handle or has an unsupported count (CAT-26);
  - a file's name does not match its header;
  - a file that is still written has a second name somewhere. A leftover
    temporary name of the same file is not a second name;
  - two files of one unit claim a role that only one file may have (CAT-22).
    The problem names both;
  - a handle names itself or its parent chain leads back to it;
  - two root-handle journals claim one database (CAT-25).
- **CAT-42.** The control object says whether the observed set is complete:
  each parent handle resolves within the logical database, each handle has
  consistent supported ancestry, the relevant headers are sound, no two
  files claim one place, and no parent chain leads back to its start.
  Header ancestry does not prove that a child-creation record committed;
  checking the model's recorded history remains gyldan-shared's work.
- **CAT-43.** A file of the family that cannot be assigned to a database is
  reported as a problem of the folder, apart from every database's control
  object: a header that is cut short or fails another check of CAT-70, an
  unknown kind, or a major version this code does not know. Only a file whose
  header passes every check is assigned to a database.
- **CAT-44.** The catalogue never chooses between two files that claim one
  place: not by name, not by time and not by which holds the newer state.
  The control object gives neither as the file of that role.

### Names

- **CAT-50.** The root-handle journal has a caller-chosen symbolic stem
  (CAT-55). Other database files are named from that stem and distinguishing
  kind/role and file coordinates, so a known file can be found after the
  required opening scan without repeating that scan for each lookup. The
  catalogue owns the filename convention; the
  kind owner supplies coordinates it does not interpret. Suffix spelling
  and replacement-file coordinates are design choices subject to CAT-54.
- **CAT-51.** For entries eligible for header inspection, if a name and a
  header disagree, the header is believed and the disagreement is reported.
- **CAT-52.** The full header scan is the normal discovery path for every
  open (CAT-39), including when names can be trusted. It finds renamed members
  and gives the complete catalogue observation from which selection is made.
  Name-based lookup after that scan must agree with the observed headers;
  it does not provide a separate opening path.
- **CAT-53.** No name is compared without regard to case, and no name relies
  on case to be distinct.
- **CAT-54.** Every creator of the same file is given the same name for it:
  the name depends on nothing that one creator has and another lacks. So two
  creations of one file collide, exactly one succeeds, and the other is told
  the name is taken (CAT-60). The same file means one place among a
  database's files: the one file a unit may have of a role, such as a unit's
  root file, or one of the several a unit may have, such as one segment,
  which its kind's owner tells from the others.
- **CAT-55.** The stem of the root-handle journal's filename is the symbolic
  name of its database. Selection follows the full scan of CAT-39. A
  directory containing exactly one selectable
  database can be opened without a selector. With several, the caller must
  select by symbolic stem or root-journal filename; no first-found default
  is allowed. Ordinary child journals and mapped root files are not counted
  as database entry points. Missing, invalid or conflicting root journals
  are reported, not silently skipped to choose another database.
- **CAT-56.** All newly created files belonging to that database use its
  symbolic stem, followed as needed by suffixes distinguishing units, roles,
  files and replacement sets. Journals have a different extension from
  mapped files. Names are a selection and creation convention; headers and
  UUID relationships alone determine membership. A prefix match cannot
  admit a file from another database, and a different prefix cannot hide a
  member found by header inspection. Exact suffix and extension spelling
  belongs to the design.
- **CAT-57.** The name `logs` directly under `.gyldan` is reserved exclusively
  for diagnostic logging. No database member or unrelated file may use that
  name. Catalogue inventory skips the entry before opening or reading it,
  regardless of its entry type or contents. A database member renamed to
  `logs` is therefore outside inventory and receives no name-mismatch
  diagnostic.

### Creating files

- **CAT-60.** A new file of any kind is created through the catalogue. The
  catalogue generates its name from the supplied database stem and file
  coordinates, writes its common header, and makes it appear
  only once it is complete, by the staged creation of gyldan-files. The
  kind's owner gives the values of the common header and the bytes of its
  kind's own header, and writes nothing of the common header itself. The
  catalogue writes both at the front of the file, the kind's own header as
  it was given, before the owner writes what follows.
- **CAT-61.** The catalogue says, for each unit of a database, which file
  that unit's writer's lock is taken on. A lock file has no header and is not
  one of the database's files; it is known by its name alone, which is
  derived from the database's UUID and the unit's. The lock itself is
  gyldan-files'.
- **CAT-62.** A database folder may be copied outside gyldan. The copy keeps
  its database, unit and file UUIDs, including those of files still written.
  Opening that copy requires no special adoption operation or identity
  rewrite. Normal validation and recovery requirements still apply to its
  files. The original and copy are separate runtime database instances even
  though their stored UUIDs match (CAT-34).
- **CAT-63.** Database entries are named in the selected folder. Opens use
  ordinary filesystem resolution, including symbolic links, without rejecting
  externally arranged links or checking containment of their targets. Physical
  identity checks remain independent of filename resolution.
- **CAT-64.** Once a file has its real name, its common header is never
  changed. Its database, file and handle UUIDs and parent list are supplied
  before naming; later files of that handle use the same ancestry. So a
  folder is read with no lock, while writers run. Opening a copied folder
  grants no exception to this rule, and creates no reparenting operation.
- **CAT-65.** What an interrupted creation left is removed only by a holder
  of the writer's lock of the unit the file was being made for, and never
  while the creation that made it can still be running. The catalogue lists
  a unit's leftovers and removes none itself. A file that cannot be shown to
  be a leftover of that unit is not listed and is kept.
- **CAT-66.** A lock file, once made, is never removed, renamed or replaced
  while the database exists, by a rebuild or by anything else. Two holders
  could otherwise each lock a different file.
- **CAT-67.** The catalogue also says, for each database, which file the lock
  of its opens is taken on: the lock an open holds for as long as it is
  open, by which gyldan-shared keeps a rebuild from replacing files under
  another open (SHR-28 there). It is a lock file as CAT-61 describes, with a
  name derived from the database's UUID alone. It is a different file from
  every unit's lock file, and CAT-66 holds for it. Shared uses byte 0 for
  writable opens and byte 1 for format recovery in this same file.

## Interface (proposed)

Namespace `gyldan::catalog`.

```cpp
class DatabaseId;       // a base::Uuid that names the logical database, not its directory
class DatabaseStem;     // CAT-55: symbolic name, distinct from a model handle label
class DatabaseSelector; // explicit stem or root-journal filename
class NamingContext;    // database stem and agreed kind-provided file coordinates
class UnitId;           // the owning handle's UUID; root may equal DatabaseId (CAT-17)
class FileId;           // a base::Uuid that names a file
class FileKind;         // eight characters: journal(), segment(), root(), ...
class FormatVersion;    // the major and the minor version of a kind, each a typed number
enum class Holders { one_in_a_unit, one_in_a_database, several }; // CAT-22, CAT-25
class FileRole {        // named roles; defined with the kinds
public:
    Holders holders() const noexcept;
};
enum class Lifetime { written, closed };
class KindReaders;     // CAT-23: owner-supplied kind-header functions, held per catalogue

struct CommonHeader {                    // as a value; its bytes are private to this repository
    FileKind kind;
    FormatVersion version;
    DatabaseId database;
    UnitId unit;
    FileId file;
    FileRole role;
    std::vector<UnitId> parents;           // direct parent HANDLES, empty for root
};

enum class HeaderCheck {                 // after good, in the order the checks are made (CAT-70)
    good, not_ours, cut_short, unknown_kind, unknown_major, bad_length, bad_checksum,
    nil_identity, unused_not_zero,
};
struct HeaderRead { HeaderCheck check; std::optional<CommonHeader> header; base::ByteCount header_length; };

base::ByteCount largest_header() noexcept;                     // CAT-18
HeaderRead read_header(base::ByteView front_of_file);          // the first largest_header() bytes, or the whole file if it is shorter
base::Bytes encode_header(const CommonHeader&, base::ByteView kind_header);

enum class ProblemKind {
    missing_parent_handle, duplicate_file_id, damaged_header, name_mismatch,
    second_name_on_written_file, unknown_kind, unknown_major, role_conflict,
    parent_list_conflict, foreign_parent_handle, repeated_parent,
    unsupported_parent_count, parent_cycle,
};
struct Problem {                         // every file and name the problem concerns
    ProblemKind kind;
    std::vector<FileId> files;
    std::vector<UnitId> handles;
    std::vector<files::FileName> names;
};

struct KnownFile {
    CommonHeader header;
    files::FileName name;
    Lifetime lifetime;
    std::optional<base::Checksum32> closed_contents; // observed, not body-verified
};
struct DatabaseInfo {
    DatabaseId id;
    std::optional<DatabaseStem> stem;             // absent when no sound unique root journal
    std::optional<files::FileName> root_journal;
    std::vector<Problem> problems;               // preserve incomplete/conflicting set diagnostics
};

enum class Completeness { complete, incomplete };              // CAT-42

class DatabaseFiles {                    // the control object
public:
    DatabaseId database() const noexcept;
    DatabaseInfo info() const;                               // CAT-31, CAT-55
    std::optional<KnownFile> root_journal() const;            // CAT-25; none on conflict/missing
    std::span<const UnitId> units() const noexcept;
    std::optional<std::vector<UnitId>> parents_of(UnitId) const; // absent on conflicting ancestry
    std::vector<KnownFile> files_of(UnitId) const;
    // CAT-20: a unit's root file; none if missing, or if two files claim to be it (CAT-44).
    std::optional<KnownFile> root(UnitId) const;
    std::span<const KnownFile> journals() const noexcept;
    std::span<const KnownFile> segments() const noexcept;
    std::optional<KnownFile> find(FileId) const;
    std::span<const Problem> problems() const noexcept;
    Completeness completeness() const noexcept;
};

enum class Created { created, name_taken };                    // CAT-60

template<files::Folder Folder>
class Catalog {
public:
    explicit Catalog(Folder& folder, KindReaders readers);   // CAT-23
    std::vector<DatabaseFiles> databases() const;              // full directory/header scan (CAT-39)
    std::vector<DatabaseFiles> scan() const;                   // same full observation (CAT-52)
    std::optional<DatabaseFiles> database(DatabaseId) const;   // select after full scan
    std::optional<DatabaseFiles> database(const DatabaseSelector&) const; // select after full scan
    std::vector<Problem> unassigned() const;                   // CAT-43: problems of the folder

    // CAT-60: makes the file under the name of CAT-54, writes its common header and then
    // `kind_header` as given, then calls `write_body`.
    template<class WriteBody>
    Created create_file(const NamingContext&, const CommonHeader&, base::ByteView kind_header, WriteBody&& write_body);
    files::FileName name_of(const NamingContext&, const CommonHeader&) const; // CAT-50, CAT-54
    files::FileName lock_file_of(DatabaseId, UnitId) const;    // CAT-61
    files::FileName open_lock_file_of(DatabaseId) const;       // CAT-67
    std::vector<files::Leftover> leftovers_of(DatabaseId, UnitId) const;   // CAT-65
};
```

## Tests required

All on a folder in memory, and a selection again on disk.

- Kind readers supplied by the caller return lifetime and a closed-content
  CRC-32C; the catalogue uses them for CAT-16, CAT-40, CAT-41 and CAT-62.
  Two catalogue instances can use independent readers, without global state
  or a dependency on journal/mapped implementations. Count reads to prove
  that catalogue reporting reads no body and changes no bytes.
- Owner validation distinguishes an unsealed segment from other damaged or
  unsupported kind metadata. Missing readers are reported as unsupported;
  no lifetime or checksum is fabricated. I/O failures remain I/O errors
  (CAT-24).

- The header: round trip; every way of damaging it refused by name; a higher
  minor version accepted and a higher major refused; a lower minor version
  read with the properties it lacks absent.
- The header's checks: for each pair of faults in one header, the result is
  the one CAT-70 puts first; an unknown major version with a bad checksum is
  reported as an unknown major version.
- A stated length below the smallest and above the largest, each refused as
  damaged with nothing past the fixed part read; a nil database UUID, a nil
  file UUID and unused bytes that are not zero, each refused as damaged.
- A change to the kind's own header leaves the common header's check good
  (CAT-14).
- A folder with several databases, each found with exactly its own files.
- Every open inventories all published candidate files before selection,
  whether directory-only, by stem or by root-journal filename. Count the
  headers read for each route; a valid selected name must not hide a renamed
  member, another database, or a folder-level diagnostic. Increase directory
  entries/header bytes and verify the scan cost grows accordingly; increase
  journal history or segment body sizes without changing headers and verify
  the catalogue scan reads no extra body bytes. Excluded temporary contents
  are never read or counted as members; metadata identity queries may establish
  temporary aliases for CAT-41.
- One root journal with several child journals is one selectable database.
  Two database roots require explicit selection; reversing directory order
  changes no result. Select by stem and root-journal filename. Duplicate
  roots for one database are a conflict, not two databases (CAT-25, CAT-55).
- Root and child journals, mapped segments and mapped root files created
  for one database share its stem and have distinct names; journals and
  mapped files use different extensions. Wrong-prefix members are found by
  headers, and matching-prefix foreign files are never admitted (CAT-56).
- A copied folder with identical stored UUIDs: catalogue observations stay
  scoped to their own folder, and opening requires no UUID-rewriting pass.
  Matching UUIDs never combine the original's files with the copy's
  (CAT-34, CAT-62).
- A database with two units: each unit's root file, journals and segments are
  given for that unit and for no other (CAT-20, CAT-40).
- A root whose handle UUID equals its logical database UUID, with an empty
  parent list, is accepted. Also accept a distinct root-handle UUID. A child
  with one direct parent reports that parent consistently from every file.
  The wire representation round-trips a list; a multiple-parent list is
  reported as unsupported first-build inheritance rather than interpreted
  as file references or a scalar parent.
- Self-parenting, an indirect cycle, a missing parent, a parent found only
  under another logical database, repeated entries and disagreeing parent
  lists are each reported. A file UUID equal to a proposed parent UUID does
  not resolve the parent unless that UUID also identifies the actual owning
  handle. File-ID duplication checks do not reject root-handle/database-ID
  equality.
- Creating more files for a handle preserves its parent list. An attempted
  reparenting or common-header rewrite after naming is rejected. Segment
  object pointers, including forward references, do not create ancestry edges.
- Each problem of CAT-41 set up and reported, and nothing else reported. Among
  them: two root files of one unit and working set, reported with both and neither chosen;
  parent handles whose ancestry leads back to where it started.
- CAT-43: a file with a damaged header, one of an unknown kind and one of an
  unknown major version are reported for the folder and for no database.
- Names: a renamed file is still found by a scan and the mismatch reported.
- CAT-54: two creators of one unit's root file, and two creators of one
  segment, are each given the same name; one creation succeeds and the other
  is told the name is taken.
- CAT-60: a file made through the catalogue holds the kind's own header, as
  it was given, directly after the common header.
- A creation interrupted at each point leaves nothing that is listed, by a
  reading from names or by a scan; a leftover temporary name that is a
  second name of a real file is not reported as a second name.
- A file removed between the listing and the reading of its header is left
  out; a file that cannot be read is an I/O error to the caller.
- A folder is read while files are being created in it, with no lock, and
  every reading is of whole headers.
- CAT-61 and CAT-67: two units of one database have different lock files;
  the lock file of the database's opens differs from both and from another
  database's; no lock file is ever listed as one of the database's files.
- CAT-65: a unit's leftovers are listed for that unit only, and a file whose
  name only resembles a temporary one is not listed.
- Two folders holding copies of one database are never combined.

## Out of scope

- Whether a journal's contents are sound, or a segment's:
  [gyldan-journal](../../gyldan-journal/dev-docs/REQUIREMENTS.md) and
  [gyldan-mapped](../../gyldan-mapped/dev-docs/REQUIREMENTS.md).
- Deciding what to do about a problem, and when leftovers are removed:
  [gyldan-shared](../../gyldan-shared/dev-docs/REQUIREMENTS.md). The
  leftovers of a unit's segment creations are also removed by gyldan-mapped,
  before it makes a segment (MAP-84 there).

## Settled choices

Choices that need no further decision.

- **The family signature** is the eight bytes `89 47 59 4C 0D 0A 1A 0A`.
- **A file in the folder that is not gyldan's is ignored** (CAT-32).
- **Headers describe handle ancestry.** They carry logical database, file
  and owning-handle UUIDs and the direct-parent handle list. This is not a
  graph of files or segment object references. Root parents are empty;
  first-build child parents are a one-entry list.
- **A missing child not represented by any header** is not the catalogue's
  to infer. Gyldan-shared notices it from the parent's committed child-creation
  record (SHR-64). An unreferenced file is not a generic catalogue orphan.
- **Common-header and closed-content checksums use CRC-32C.** The common
  checksum protects each header; kind owners protect and verify their files'
  contents. Parent-handle entries have no file-checksum field.
- **Each kind's owner reads its private header for the catalogue.**
  gyldan-shared supplies the readers. The catalogue retains lifetime and
  checksum reporting and handle-ancestry validation (CAT-23, CAT-24).
- **Ordinary folder copies preserve all stored UUIDs.** Logical database
  identity and the identity of a runtime database instance are distinct.
  Runtime identification may be ephemeral; its representation and lifetime
  are not prescribed here. No pre-opening reidentification is required.
- **Several named databases may share one directory.** Each root-handle
  journal's stem names its database. Directory-only opening selects the
  sole database; otherwise a stem or root-journal filename is required.
  Related files use that stem with distinguishing suffixes, and journals
  and mapped files have different extensions (CAT-25, CAT-55, CAT-56).
- **Every open scans the directory before selection.** The catalogue lists
  file UUIDs and database/unit ownership from headers, with kind-owner metadata
  results. Named selection does not skip discovery. This is a metadata scan,
  not replay of all records or a full-body integrity audit (CAT-39, CAT-52).

## Deferred

Not in the first build. Each is an addition that can be made later without
undoing what is built first.

- **A database made from a copy remembering where it came from.** It needs a
  third identity in the header, for a family of databases. CAT-62 is in the
  first build without it.
- **A database spanning folder namespaces.** Database entries are selected
  from one folder (CAT-63); ordinary filesystem link resolution does not create
  a catalog-managed multi-folder feature.
- **Inheritance from multiple parent handles.** The common header already
  stores a list, but the first build supports one parent per child. Parent
  precedence, multiple-parent merge semantics and their model API are not
  prescribed by the list encoding. Reparenting is not authorized.

## Relationship boundary

Common-header relationships describe handle ancestry. Per-file UUIDs,
common CRC-32C, unique-role checks and kind-owned content validation provide
file integrity; parent entries carry no file checksum or incoming-file-link
requirement.

Kind-specific relationships remain with their owners. JRN-11's previous-file
UUID belongs to the journal's private file chain. Shared validates committed
child creation and cross-handle history from journal records. Neither is a
parent-handle entry or a separate catalogue-wide file graph.

## Settled naming decisions and implementation checks

Decisions 1 and 2 are settled by CAT-23/24 and CAT-34/62. Decisions 3 and 4
are settled at the requirement level by CAT-25 and CAT-50 through CAT-56:
several named databases may share a directory, with a shared stem and
distinct journal/mapped extensions. The catalogue design proposes the exact
filename grammar; it needs no further user choice merely to spell suffixes.

The implementation must demonstrate that two creators of the same logical
file use the same name (CAT-54), and that replacement files prepared beside
old files have distinguishable names. Opening must never mix working-copy
sets during rebuild (MAP-62). Choosing a filename does not itself prove the
replacement publication protocol. Runtime database-instance identity remains
separate from both symbolic names and stored UUIDs.
