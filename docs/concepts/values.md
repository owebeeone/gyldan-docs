# Property values and keys

Generated object properties use ordinary Python values whose acceptable kinds
are declared by the concept schema. Reference attributes accept compatible
generated objects, and collection attributes expose guarded list/map views.

| Property kind | Generated-object value |
| --- | --- |
| `string` | `str` |
| `bytes` | Immutable Python `bytes` |
| `number` | A signed 64-bit integer or binary64 real |
| `bigint` | Arbitrary-size Python `int` |
| `boolean` | `bool` |
| `null` | Explicit null through `None` |
| `concept_instance` | A compatible generated object, or targetless `None` when accepted |
| `unknown` | A supported scalar whose kind is selected by its payload |

For fields declared by Book's schema, application code looks like:

```python
with handle.transaction():
    dune.pages = 412
    dune.serial = 2**100
    dune.author = frank
```

Here pages must be a number field, serial a bigint and author a compatible
reference field. Python integers do not erase schema distinctions: a value too
large for a number field is refused rather than silently changing its kind.
The declaration helper maps a Python `int` annotation to a bigint property.

The `bytes` kind accepts every byte value and preserves `b""` as a present
value. Use the same type for list entries and map values. Map keys use the
boolean, integer, real and text kinds. Range and sort comparisons use unsigned
lexicographic byte order. [Store and query bytes](../tutorials/bytes-queries.md)
shows the declarations and queries against a reopened native catalog.

## Collections

For declared list/map properties, mutate their views inside a transaction:

```python
with handle.transaction():
    dune.tags.append("classic")
    dune.ratings["reader"] = 5
```

The concept must define tags/ratings with the relevant shape and element kind.
Outside a writable transaction, collection access is read-only. References
inside collections still accept generated objects and retain target checks.

Keys retain their kinds. Python's ordinary dict can collapse keys such as True
and 1 before Gyldan receives them. When those distinctions matter, construct a
`gyldan.KeyMap` from typed pairs:

```python
from gyldan import KeyMap

ratings = KeyMap([(True, 1), (1, 2), (1.0, 3), ("1", 4)])
```

The selected schema still validates whether these keys/values are acceptable.
Do not convert all keys to strings merely to fit a JSON object representation.

## Absent, null and targetless reference

Absence means no stored value at a property/key. Explicit null is a value whose
kind is null. A targetless reference retains reference kind but has no UUID.

The object facade interprets None according to the property: for a reference it
represents a targetless reference; for a null property it is explicit null; for
other optional scalar fields it can remove the value. Required/default rules
remain authoritative. Collection entries cannot use absence as a normal value.

## Native scripting and CLI boundary formats

The native dictionary/JSON surface uses explicit tags rather than generated
objects. A bigint is `{"$bigint": "decimal digits"}`, a reference is
`{"$ref": "uuid"}`, and a targetless reference is `{"$ref": null}`. Its bare null
is explicit null, and its plain integer uses the signed 64-bit number kind.
Use `{"$bytes": "AP8="}` for `b"\x00\xff"` and `{"$bytes": ""}` for `b""`.
The tag carries canonical standard Base64 with padding where required.
These boundary forms should not replace generated-object attribute values in
application code.

JSON files are UTF-8. CLI schema/record input rejects duplicate fields and
nonstandard NaN/Infinity constants. Arbitrary nested JSON does not automatically
become a concept instance. See the [native scripting tutorial](../tutorials/native-library.md)
for that lower-level surface.
