# Implementation and qualification status

Status reviewed 18 November 2026. Gyldan is in active development. This page
separates available interfaces from the exact source snapshots that have test
evidence. A newer working tree does not inherit an earlier matrix automatically.

## Available interfaces

| Surface | Available scope | Important boundary |
| --- | --- | --- |
| Python application model | YIDL-generated classes, transactions, queries, collections and folder helpers through ObjectHandle/Core Py | Primary application interface; Shared Py's compatible native adapter is being connected and requires exact-source qualification |
| Existing low-level Shared Python/CLI | Catalog create/list/open, logging, scripting transactions, concepts, records, folders and historical views | Its dictionary-oriented NativeHandle checkpoint alone does not establish full Core Py conformance; child/merge CLI commands are not exposed there |
| C++ Engine/Memory | Model, real storage bindings, queries, history, merges and logical capture/replay | Memory does not provide native file durability |
| C++ Shared | Native factory, journal/mapped assembly, recovery, activation and sealed repair | Functional evidence and physical device power-loss acceptance remain separate |
| Diagnostics | Owned structured capture, category thresholds, native delivery and Python controls | Diagnostic output is not the replay journal |

## Recorded evidence

| Checkpoint | Evidence | Scope limit |
| --- | --- | --- |
| Engine `091ffe24`, Memory `1f6d7da0`, workspace `268ca689` | 13 GCI profiles, 24 configurations, 1,360 passing cases; zero failures/errors/skips | Committed-source snapshot `b5e310b9d812010c349d289ed70a9ecbe729143c32f72fb153467ca3e0d4d20c`; later Shared/provider work excluded |
| Archived Shared E | 13 profiles, 24 fresh XML reports, 1,104 passing cases; zero failures/errors/skips | Native frozen source; newer logging/dependency changes excluded |
| Shared E provider source | 88 fresh XML reports, 5,918 passing cases across Files/Catalog/Journal/Mapped | Exact provider inputs/projections audited; later source changes excluded |
| Initial Shared Python catalog/logging bridge | Seven GCI profiles, Debug and Release; 22 plugin tests per configuration | Source `807da8b772292000a7771029144428c67a2a52cc8727ecabc5fef598f3bba1fd`; precedes model/CLI expansion |
| Native model/CLI expansion | Installed Debug wheels: WSL GCC/CPython 3.14, 26 passed; Windows 11 MSVC/CPython 3.13, 25 passed plus one creation-capability skip; strict MSVC Release builds | Local qualification; no new full Mac/Pi/all-Release matrix claimed |

Shared E's Pi primary builds ran on XFS. Verified identical artifacts then ran
complete, unfiltered CTest on ext4 and Btrfs fixtures, with fresh output for each
configuration. Those are filesystem runtime qualifications, not independent
primary compilations on every filesystem.

The x86-64 Mac profiles execute through Rosetta on Apple Silicon. They do not
qualify native Intel hardware. GCI used actual configured compilers and selected
extension interpreters; controller Python can differ from extension Python.

## Current limits

- Native Windows durable recursive-directory creation remains unsupported by
  Files. Opening an existing compatible database is a separately exercised path.
- The low-level native scripting checkpoint is not evidence of full Core Py
  provider conformance. Shared Py's generated-object/native adapter integration
  is active work; its completion must be established against the bundled source.
- General native Python query expressions and generated-object integration need
  their adapter qualification. Migrations and destructive CLI restore are not
  supplied by the recorded low-level bridge.
- Physical query indexes, reclamation and other explicitly deferred features
  are separate from the working first-build model semantics.
- Functional native recovery tests do not establish power-cut survival for
  every device/controller. No general one-command native backup/restore workflow
  is claimed by the current CLI.
- Subinterpreter and free-threaded Python qualification is not claimed.

The owning repositories' validation reports retain exact hashes, reports,
compilers, actual test output and capability limits. This site's source
provenance identifies which owner records were imported. When evidence changes,
update the corresponding row rather than replacing a failure with an inferred
pass.

See [platform capabilities](../operations/platforms.md),
[compatibility](compatibility.md), and [recovery boundaries](../operations/recovery-and-backups.md).
