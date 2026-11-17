# Link generated objects

A reference property accepts a compatible generated object. Application code
can assign `task.owner = person` and read `task.owner.name`; UUID identity and
wire conversion stay at the object/provider boundary.

For a new schema:

```python
with handle.transaction():
    person_concept = handle.create("concept", name="Person")
    person_concept.properties["name"] = handle.create(
        "property", name="name", property_type="string", required=False
    )
    task_concept = handle.create("concept", name="Task")
    task_concept.properties["title"] = handle.create(
        "property", name="title", property_type="string", required=False
    )

with handle.transaction():
    task_concept.properties["owner"] = handle.create(
        "property", name="owner", property_type="concept_instance",
        required=False, target_concept=person_concept
    )

with handle.transaction():
    person = handle.create("Person", name="Ari")
    task = handle.create("Task", title="Review the library", owner=person)

assert task.owner.name == "Ari"
```

A target requiring Person accepts its derived concepts too. An unrelated Book
or arbitrary object is not a compatible reference. Scope and selected-view
checks also apply; UUID-like text does not bypass them.

## Read related objects at one version

```python
from gyldan import instance_id

view = handle.at(handle.get_version())
old_task = view.get(instance_id(task))
assert old_task.owner.name == "Ari"
```

Both the Task and referenced Person are read in that captured view. Another
writer can advance current state without changing this inspection.

## Update or clear an optional reference

```python
with handle.transaction():
    other = handle.create("Person", name="Sam")
    task.owner = other

with handle.transaction():
    task.owner = None
```

For a reference property, the object facade encodes None as a targetless
reference. This differs from None on an optional ordinary scalar, which can
mean removing its value. Schema acceptance remains authoritative.

The native scripting/JSON interface instead uses explicit `{"$ref": ...}`
tags. Keep those boundary formats out of generated-object application code;
see [Native Library](../tutorials/native-library.md) when using that lower-level API.
