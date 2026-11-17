# The Gyldan data model

Gyldan stores concept instances with UUID identities, typed properties and
transactional history. Its model describes both application records and schema.

## Catalog, database, session and handle

A **catalog** discovers databases associated with a filesystem directory. It
can contain more than one database, so opening may require a name, database UUID
or root-journal selector. Inventory can report problems without treating a
filename as the database's identity.

A **database** has a persisted logical UUID. An open **session** owns runtime
resources and access to that database. Closing it invalidates the model handles
obtained through it. Reopening creates a new session for the same persisted
database; it does not resurrect closed Python wrappers.

A **handle** selects a logical layer/view and supplies the boundary for a
transaction. The native scripting root label defaults to `main`. Each handle
has local change numbers. A complete version records the selected ancestry
coordinates as well as the handle's own change.

## Concepts and instances

A **concept** describes a kind of record, such as Book or Author. A **property
definition** describes one field's kind, required status and optional metadata.
An **instance** has a UUID, a concept and its stored property values.

The builtins `concept` and `property` are themselves concepts. Creating Book
and its title definition is a normal schema transaction, and
`handle.records("concept")` returns concept records through the same native
scripting surface used for `handle.records("Book")`.

Names help locate schema; UUIDs identify records and references. A Book's title
can change while its UUID remains the same. Ordinary instances do not acquire
identity from display names, filenames or their position in a returned list.

## Values and relationships

Scalar properties hold a single value. Keyed properties associate values with
keys; native script output represents them under a separate `keyed` member.
A reference stores an instance UUID rather than copying that instance's fields.
Reference target constraints can name a concept and accept its derived concepts.

A Folder is a normal concept whose entries are keyed references. Folder
membership does not imply ownership or deletion of the target record, and a
record may belong to several folders.

## Generated objects in application code

The Python object layer generates schema-backed classes using YIDL templates.
An application reads `dune.title`, assigns `dune.pages` in a transaction, follows
`dune.author.name` and builds expressions with `query(Book)`. `handle.create`
returns instances of those generated classes. Persisted UUIDs are available
through `gyldan.instance_id` when an identity must cross an application boundary.

See the [Library tutorial](../tutorials/library.md) for this primary Python
workflow. Its Shared route connects ObjectHandle to the native Core Py provider
and verifies persistence after reopening; its optional reference route is
explicitly selected and creates no native files.

## Native scripting representation

```json
{
  "id": "record-uuid",
  "concept": "Book",
  "properties": {"title": "Dune", "pages": 412},
  "keyed": {}
}
```

The native CLI and lower-level scripting methods use this plain dictionary
shape. The native provider also implements the complete current Core Py handle
contract consumed by ObjectHandle, so application code can use generated classes
and attributes over the same persisted model. Multiple-parent native handles
remain outside the current supported capability.

Continue with [values](values.md), [schema](schema.md),
[transactions](transactions.md) and [versions](versions.md).
