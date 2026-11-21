# Values, keys, schema and errors

This page is generated from committed, pinned source snapshots.
The [source inventory](sources.md) identifies each exact revision; later
working-tree changes are outside this reference.

Source: [gyldan-core-py: src/gyldan_core/values.py](https://github.com/owebeeone/gyldan-core-py/blob/e4a9c6ee9d6d520efd9bbf1fd59e4b42b5fccbec/src/gyldan_core/values.py); [gyldan-core-py: src/gyldan_core/errors.py](https://github.com/owebeeone/gyldan-core-py/blob/e4a9c6ee9d6d520efd9bbf1fd59e4b42b5fccbec/src/gyldan_core/errors.py); [gyldan-core: include/gyldan/core/value.h](https://github.com/owebeeone/gyldan-core/blob/b58360fb547051f63a7cb77bc80818b2dee36297/include/gyldan/core/value.h); [gyldan-core: include/gyldan/core/errors.h](https://github.com/owebeeone/gyldan-core/blob/b58360fb547051f63a7cb77bc80818b2dee36297/include/gyldan/core/errors.h).

## Generated objects and typed Core values

Application code uses generated object attributes and collections through
`ObjectHandle`. The native Core Py adapter transports `PropertyValue`,
`PropertyType`, `QueryKey`, query conditions and captured schema descriptors.
References are generated objects at the application layer and typed identities
at the provider boundary. Unrestricted typed bigint values and integer keys use
sign/magnitude transport, preserving values beyond CPython's decimal-digit guard
without changing that process-wide guard.

## Lower-level scripting and CLI transport

| Kind | Native Python/CLI representation | Notes |
| --- | --- | --- |
| Text | Python string / JSON string | UTF-8 text, including embedded NULs; not a length-sorted byte string. |
| Number, integer | Python int / JSON integer within signed 64-bit range | Boolean is a distinct kind. |
| Number, real | Python float / JSON decimal | Floating identity and numeric query equality are separate concerns. |
| Big integer | `{"$bigint": "decimal text"}` | Exact arbitrary-size signed integer. |
| Boolean | `True`/`False`, JSON `true`/`false` | Not an integer property value. |
| Explicit null | `None`, JSON `null` | Distinct from absence and a targetless reference. |
| Reference | `{"$ref": "UUID"}` | Engine validates the visible target and required concept inheritance. |
| Targetless reference | `{"$ref": None}` / `{"$ref": null}` | A reference value with no target. |

These are the legacy NativeHandle/CLI transport forms, retained as conveniences
on CoreHandle. Decimal JSON bigint tags still obey Python's decimal conversion
guard; that limitation does not apply to the qualified typed Core bigint path.

## Property definitions

Properties have a name, type and required flag. Metadata can describe a default,
shape, target concept, element/value types and Python name. Concept inheritance
contributes inherited definitions. A required Person reference accepts Person or
a derived concept such as Manager, while a Book is incompatible. The Engine
performs schema/reference validation; a helper does not bypass it.

Concepts and property definitions are ordinary model instances with published
builtin UUIDs. Their metadata is data, so changes participate in normal
transactions and history. Migrations/conversions are deferred; incompatibility
does not trigger an implicit conversion.

## Keys and ordering

A scalar uses the no-key selector (`None`). Keyed values can use boolean,
integer, real and text keys. Key kinds remain distinct even when Python equality
would collapse them. Core Py's `QueryKey` preserves kind identity when building
a mapping containing, for example, both integer `1` and real `1.0`.

Integer ordered-key encoding canonicalizes equal integer values across supported
integer widths. Text uses escaped termination so embedded zero bytes and lexical
prefixes remain ordered. Full encoded-key comparison is tuple-lexicographic;
it does not implement an AND of independent inequalities. Field-aware comparison
reports the part that ended a match. Index seek/zigzag algorithms belong to
query/storage traversal, not key generation.

## Core Py error vocabulary

| Exception | Meaning / caller action |
| --- | --- |
| `NotThere` | Requested model entity/value/change is absent; inspect its named reason. |
| `NotAcceptable` | Invalid value/schema/name/type; correct the request. |
| `NotAllowed` | Operation violates state/view/lifecycle rules. |
| `WriterBusy` | Another writer holds the relevant unit authority; do not assume a transaction began. |
| `DatabaseRefused` | Catalog/open selection or native database admission was refused. |
| `StagingIOError` | Proven staging I/O noncommit, with cause and attempt identity; follow the failed-attempt acknowledgment/recovery contract. |
| `CommitOutcomeUnknown` | Commit outcome is uncertain; determine the outcome before retrying the logical operation. |

The native provider maps named model failures into this Core Py vocabulary and
preserves journal causes and attempt/outcome evidence. Boundary misuse and
native I/O can additionally raise Python `ValueError`, `TypeError`, `OSError`
or `RuntimeError`. Native Files `OSError` carries operation/category/capability
evidence. Preserve that evidence when reporting failures. Translation coverage
does not itself establish genuine native append-failure injection or physical
power-cut qualification.

## Failure boundaries

For a proven noncommitted staging failure, live reads return the transaction's
starting view. An explicit failed attempt remains open/read-only until its end
acknowledgment; a later transaction can recover and begin in the same session.
Immutable captured views retain their own snapshots. This differs from uncertain
commit I/O, where retrying a logical operation without outcome resolution can
duplicate effects. Lifecycle/BEGIN failures must not leave a phantom transaction.

The CLI rolls back when a command body fails and propagates commit failures.
It reports failure, not successful publication, for exceptions. Neither a generic
`OSError` nor matching error text proves a noncommit. Physical power-loss recovery
and native capability qualification are provider concerns; Memory's logical
capture/replay tests do not establish those guarantees.
