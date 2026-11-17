"""Run the generated-object Library example with the in-memory reference provider.

Usage: python examples/object_layer.py
Requires installed gyldan-python and gyldan-test-py. It creates no native files.
"""


def main():
    from gyldan import ObjectHandle, instance_id, query
    from gyldan_testing import MemoryStorage

    storage = MemoryStorage()
    handle = ObjectHandle(storage.get_handle("example"))

    with handle.transaction():
        book_concept = handle.create("concept", name="Book")
        book_concept.properties["title"] = handle.create(
            "property", name="title", property_type="string", required=False
        )

    with handle.transaction():
        dune = handle.create("Book", title="Dune")
        hobbit = handle.create("Book", title="The Hobbit")

    books = query(handle.get_class("Book"))
    assert books.where(books.title == "Dune").first() is dune
    assert dune.title == "Dune"
    print(instance_id(dune), dune.title)

    from gyldan.folders import install_folders, allow_in_folders, add, entries

    install_folders(handle)
    with handle.transaction():
        allow_in_folders(handle.get_concept("Book"))

    with handle.transaction():
        shelf = handle.create("Folder", name="Reading")
        # Obtain Book wrappers from this handle's current schema.
        current_dune = handle.get(instance_id(dune))
        add(shelf, current_dune)

    assert any(instance_id(item) == instance_id(dune) for item in entries(shelf))
    print("Object-layer example completed")


if __name__ == "__main__":
    main()
