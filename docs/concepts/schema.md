# Schema, inheritance and generated classes

Schema is normal database data. Builtin Concept and Property metadata provide
the vocabulary; application transactions create their own concepts and property
definitions. YIDL-generated Python classes reflect the committed schema visible
in an ObjectHandle.

## Define properties as metadata objects

```python
with handle.transaction():
    book = handle.create("concept", name="Book")
    book.properties["title"] = handle.create(
        "property", name="title", property_type="string", required=True
    )
    book.properties["pages"] = handle.create(
        "property", name="pages", property_type="number", required=False
    )

Book = handle.get_class("Book")
with handle.transaction():
    dune = handle.create("Book", title="Dune", pages=412)
assert isinstance(dune, Book)
```

Book's `properties` is a map of generated Property objects. Metadata can also
include defaults, shapes, element/value types, reference targets and Python
names. The provider validates their combination; arbitrary metadata is not
accepted merely because Python can express it.

Commit a new concept before asking for instances of its generated class.
`handle.create` returns generated instances; direct `Book(...)` construction
is not the public database-creation API.

## Declare simple scalar fields

`ObjectHandle.define` also accepts a Python declaration for simple scalar fields:

```python
class CounterFields:
    label: str
    count: int

with handle.transaction():
    handle.define(CounterFields, name="Counter")

Counter = handle.get_class("Counter")
```

Here `int` declares bigint, `float` declares number, and `str`/`bool` declare
string/boolean. The declaration is schema input, while Counter is the generated
class. References and collection metadata can be expressed with ordinary
Concept/Property objects. Use explicit metadata when that distinction matters.

## Inheritance and targets

Concepts have an `extends` reference map. Folder helpers are one convenient
example: `folders.allow_in_folders(book_concept)` attaches the FolderEntry
parent. Inheritance supplies fields and defines reference compatibility.

A reference property can target a visible concept:

```python
person_concept = handle.get_concept("Person")
with handle.transaction():
    task_concept = handle.create("concept", name="Task")
    task_concept.properties["owner"] = handle.create(
        "property", name="owner", property_type="concept_instance",
        required=False, target_concept=person_concept
    )
```

The owner attribute accepts a generated Person object or an instance of a
transitively derived concept such as Manager. An unrelated Book cannot satisfy
Person merely because both have a name field.

## Evolving definitions

For ordinary schema edits, look an instance up in the desired handle view
when you need its current generated class. Historical handles generate
classes for their captured schema.

An explicitly published migration can evolve the fields or validators of an
existing concept. A live reference follows that record's effective definition
and values when conversion succeeds. A fixed view keeps its captured definition
and values. Compatible additions such as an optional field with a default can
still use an ordinary schema edit. See the
[migration tutorial](../tutorials/schema-migrations.md) and
[Python migration API](../reference/migrations.md).
