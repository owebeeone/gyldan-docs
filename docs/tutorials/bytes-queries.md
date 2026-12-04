# Store and query bytes

Use a `bytes` property for binary values such as signatures or protocol fields.
This walkthrough uses generated Python objects over the file-backed Shared
provider. Install coordinated alpha builds of `gyldan-python`, `gyldan-core-py`,
`gyldan-validator` and `gyldan-shared-py` with bytes support. Follow
[the installation guide](../getting-started/installation.md) for your platform.

Run the Python blocks in order from a directory where `packet-data` is a new
path. The example writes a native catalog there and reopens it read-only.

## Declare and store binary values

`bytes` declares a scalar. Use `list[bytes]` for list entries and
`dict[QueryKey, bytes]` for map values. A `byte_length` rule can set an
inclusive size bound on a bytes property.

```python
from pathlib import Path

from gyldan import ObjectHandle, QueryKey, concept, concept_property, query
from gyldan_core import NotAcceptable
from gyldan_core.validation import value
from gyldan_shared import Catalog


@concept
class Packet:
    label: str
    payload: bytes = concept_property(validator=value.byte_length(max=3))
    parts: list[bytes]
    fields: dict[QueryKey, bytes]


path = Path("packet-data")
assert not path.exists()
catalog = Catalog(path)
with catalog.create("packets") as database:
    database_id = database.database_id()
    handle = ObjectHandle(database.get_handle("main"))

    with handle.transaction():
        handle.define(Packet)

    with handle.transaction():
        handle.create("Packet", label="empty", payload=b"")
        handle.create("Packet", label="prefix", payload=b"\x80")
        extended = handle.create(
            "Packet",
            label="extended",
            payload=b"\x80\x00\xff",
            parts=[b"\x80\x00\xff"],
            fields={"raw": b"\x80\x00\xff"},
        )
        handle.create("Packet", label="high", payload=b"\xff", parts=[b"\xff"])
        handle.create("Packet", label="missing")

    try:
        with handle.transaction():
            extended.label = "discarded"
            extended.payload = b"\x80\x00\xff\x01"
    except NotAcceptable as error:
        assert error.reason == "validator_failed"
    else:
        raise AssertionError("The payload exceeds its byte_length limit")

    assert extended.label == "extended"
    assert extended.payload == b"\x80\x00\xff"
```

The failed edit rolls back both changes. The stored values include an empty
sequence, an embedded zero byte, and bytes above `0x7f`.

## Query the reopened catalog

Bytes compare lexicographically by unsigned byte value. A shorter equal
prefix sorts first in ascending order, so `b"\x80"` comes before
`b"\x80\x00\xff"`, and both come before `b"\xff"`.

For a scalar or a selected entry, `contains()` finds a contiguous substring
of the same kind. A bytes needle searches bytes, and a text needle searches
text. For a whole list or map, `contains()` tests whether an entire entry
equals the operand.

```python
with catalog.open(database_id=database_id, read_only=True) as database:
    handle = ObjectHandle(database.get_handle("main"))
    q = query(handle.get_class("Packet"))
    ordered = q.order_by(q.payload.asc())

    cases = [
        ("Equals empty bytes", q.where(q.payload == b""), ["empty"]),
        (
            "Bytes in range",
            ordered.where(q.payload.between(b"\x80", b"\x8f")),
            ["prefix", "extended"],
        ),
        ("Ascending", ordered, ["empty", "prefix", "extended", "high", "missing"]),
        ("Bytes substring", q.where(q.payload.contains(b"\x00\xff")), ["extended"]),
        ("Text substring", q.where(q.label.contains("pre")), ["prefix"]),
        ("Whole list entry", q.where(q.parts.contains(b"\xff")), ["high"]),
        ("Whole map entry", q.where(q.fields.contains(b"\xff")), []),
        (
            "Selected list entry substring",
            ordered.where(q.parts[0].contains(b"\xff")),
            ["extended", "high"],
        ),
        (
            "Selected map entry substring",
            q.where(q.fields["raw"].contains(b"\xff")),
            ["extended"],
        ),
        (
            "Empty substring",
            ordered.where(q.payload.contains(b"")),
            ["empty", "prefix", "extended", "high"],
        ),
        ("Missing payload", q.where(q.payload.missing()), ["missing"]),
    ]
    for description, result, expected in cases:
        labels = [packet.label for packet in result]
        assert labels == expected, description
        print(description, labels)

    try:
        q.payload.contains("text")
    except TypeError:
        pass
    else:
        raise AssertionError("A bytes property requires a bytes needle")
```

```text
Equals empty bytes ['empty']
Bytes in range ['prefix', 'extended']
Ascending ['empty', 'prefix', 'extended', 'high', 'missing']
Bytes substring ['extended']
Text substring ['prefix']
Whole list entry ['high']
Whole map entry []
Selected list entry substring ['extended', 'high']
Selected map entry substring ['extended']
Empty substring ['empty', 'prefix', 'extended', 'high']
Missing payload ['missing']
```

The empty needle matches each stored bytes value, including `b""`. A missing
value remains outside the match. [Property values and keys](../concepts/values.md)
describes the distinction and the Base64 tag used by the scripting CLI.

## Use bytes on existing catalogs

The bytes-capable alpha uses journal record encoding 3. If an earlier catalog
requires conversion, use [the journal upgrade tool](../operations/journal-upgrades.md)
from the target build.
