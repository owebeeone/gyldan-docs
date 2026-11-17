# Contributing documentation

This site gives readers one route through Gyldan. Component repositories remain
the owners of API definitions, executable examples and implementation evidence.
A source import must retain its original repository, revision and path.

## Choose the right page

| Content | Home |
| --- | --- |
| First successful task | Quickstart |
| A connected learning sequence | Tutorial |
| Meaning and guarantees | Concept page |
| A specific application problem | Recipe |
| Exact signature, option or value representation | Reference |
| Deployment, diagnosis and maintenance | Operations |
| Component responsibilities and data flow | Architecture |
| Requirements, proposals and design experiments | Owning repository's `dev-docs/` |

Keep user-facing instructions close to the public interface. An internal root
bundle or recovered native slot is useful architecture context; it does not
belong in the steps for adding a Book unless the user must act on it.

## Write examples against a real interface

Most application examples should use YIDL-generated classes through
`gyldan.ObjectHandle` and an explicitly compatible provider. State which
package/provider the example uses and how it is installed. Shared Py's native
Core Py adapter now supports this application model through
`ObjectHandle(database.get_handle("main"))`. Describe its exact source and
qualification rather than freezing the older scripting-only limitation into
permanent product guidance. Keep later native capability changes separate from
the captured provider baseline's evidence.

Use dictionary-oriented `NativeHandle` examples for low-level native operations,
CLI behavior or binding work, and label that scope. They must not call methods
that exist only on the full object/provider interface. Reference-provider
examples must not be presented as persistent native storage, and an unavailable
native adapter must never trigger a silent memory-provider fallback.

Examples should use a fresh destination, show how to close/reopen, and retain
returned UUIDs/change acknowledgments when later steps depend on them. Use JSON
files where shell quoting would distract from the task. Historical reads should
use a recorded change or explain what `previous` means at that exact point.

For tutorials that create schema or data, cover rollback and an invalid input
as well as success. Keep persistent examples isolated from a developer's real
database. A cleanup step may remove only the example's known owned location.

## Keep reference reproducible

Generate CLI signatures/options from the parser when practical. Review the
behavioral explanation separately: help output does not describe transaction
outcomes, scan cost or lifetime rules. API reference must name defaults, value
kinds, ownership, exceptions and qualification boundaries.

When importing component docs, update the pinned source inventory and regenerate
through the site's tools. Avoid editing an imported snapshot as though it were
the authoritative component source. Fix the owner page, then update the import.

## Verify the change

Run the site's documented build/check commands. Check internal paths and anchors,
navigation, generated references and diagrams. Where an example changes API
behavior, run it against the actual installed package and record the environment.
A successful Markdown render alone does not prove code works.

Review narrow and wide screens and code-block readability before publishing.
Screenshots should illustrate an interface that needs one, not duplicate text
that will become stale. Search and navigation should lead to both a task guide
and its exact reference.

## Describe maturity honestly

Use “implemented,” “qualified,” “deferred” and “not exposed by this binding”
precisely. Test counts qualify a source snapshot and environment; they are not a
percentage-complete score. Keep known native capability limits visible without
turning every future enhancement into a current installation prerequisite.

Never turn controlled-fault testing into an unqualified physical power-loss
claim. Do not publish a backup, upgrade or repair recipe until its required
procedure has been exercised. See [release status](../releases/status.md).
