# Versions and compatibility

Several version domains participate in one Gyldan application. Keep them
separate when installing, opening data and reporting failures.

| Domain | Meaning |
| --- | --- |
| Python distribution version | The installed package/API release |
| Wheel tag | CPython ABI, operating system and architecture of the native extension |
| Component revision/source manifest | The exact coordinated implementation and dependencies |
| Native/logical format metadata | The owning provider's supported on-disk or recorded representation |
| Model change number | One handle's committed history position |
| Concept/property UUID | Identity of schema objects used by data and records |

Matching `0.1.0` labels on packages do not independently prove that arbitrary
component revisions or wheels are interchangeable. A model change number is
not a file-format version or a cross-handle global timestamp.

## Install coherent inputs

The native application path now uses the implemented Core Py adapter through
`ObjectHandle(database.get_handle("main"))`. Older scripting-only wheels do not
establish that surface merely because they share a distribution version string.
Check the adapter revision and qualification boundary in [release status](status.md).

Use wheels matching the target interpreter/platform. For source builds, use a
coordinated workspace lock or the dependency revisions recorded by a qualified
checkpoint. Record the Python package versions, component commits and native
compiler/interpreter when reproducing behavior.

A source build can locate sibling C++ packages or an installed CMake prefix.
Do not accidentally combine a new header set with older compiled native or Taut
foundation owners. Use exported targets and the intended build environment.

## Ontology evolution

Concepts and properties are identified by UUID. A compatible extension can keep
existing identities when the resulting semantics remain compatible. Missing
required UUIDs fail at the appropriate use/validation boundary; replay does not
silently replace them with similarly named objects.

There is no additional invented baseline marker in this design. Core builtin
UUIDs are fixed, and the recorded bootstrap is the root's ordinary change 1.
The provider's existing record/file format metadata remains a separate concern.

The [Python schema migration API](../reference/migrations.md) evolves existing
concepts on qualified alpha revisions. An application explicitly prepares,
assesses and publishes a transition. Live reads can then stage supported
conversions, and a merge can use the receiving parent's approved path.
These operations work within the model's schema and history. Earlier alpha
storage formats and APIs carry no backward compatibility guarantee.

## Native working copies and journals

The kind version is stored in the common header of each file. Each kind
has its own version domain.

| File kind | Current format | What the version covers |
| --- | --- | --- |
| Working-copy root | 4.0 | Publication metadata and the physical tree layout for the handle's working set |
| Numbered segment | 2.0 | The segment envelope. The matching working-copy root governs how its tree payloads are interpreted. |
| Journal framing | 1.0 | How journal chunks and commits are stored |
| Journal logical records | 3 | The encoding of changes, including persistent map positions and bytes values |

An earlier mapped working copy with a supported journal can be
[rebuilt on writable open](../operations/recovery-and-backups.md#normal-reopening).
For the bytes-capable alpha, logical records 1 and 2 require the separate
`gyldan-journal-upgrade` command. Logical records 3 open directly.
The reader refuses unknown formats. Close clients from earlier alpha builds
before the first upgrade to the advisory region protocol.

## Before an upgrade

1. Identify the installed and proposed versions and their supported native
   formats/API surfaces.
2. Read their qualification and release notes, including capability changes.
3. Retain a separately preserved, consistent copy through a qualified procedure.
4. Exercise opening, schema/data reads, history and future writes on a test copy.
5. Resolve missing schema identities or unsupported formats explicitly before
   allowing the new version to modify the intended database.

The journal upgrader writes a new catalog. Use the supported conversion path
for your source format and verify the destination before switching clients.
Keep the original catalog for use with its earlier release.

See the [journal-upgrade workflow](../operations/journal-upgrades.md)
and [requirements for a format-changing release](../contributing/journal-formats.md).

See [qualification status](status.md) and
[preservation/backup boundaries](../operations/recovery-and-backups.md).
