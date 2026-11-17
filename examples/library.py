"""Run the generated-class Library workflow with an explicitly selected backend.

Usage: python examples/library.py --backend reference
The reference backend is in-memory, not persistent native Shared storage.
run(handle) is backend-independent and can accept a qualified ObjectHandle adapter.
"""
import argparse


def run(handle):
    from gyldan import instance_id, query
    from gyldan import folders

    folders.install_folders(handle)

    with handle.transaction():
        author_concept = handle.create("concept", name="Author")
        folders.allow_in_folders(author_concept)
        author_concept.properties["born"] = handle.create(
            "property", name="born", property_type="number", required=False
        )

        book_concept = handle.create("concept", name="Book")
        folders.allow_in_folders(book_concept)
        book_concept.properties["title"] = handle.create(
            "property", name="title", property_type="string", required=True
        )
        book_concept.properties["pages"] = handle.create(
            "property", name="pages", property_type="number", required=False
        )

    with handle.transaction():
        book_concept.properties["author"] = handle.create(
            "property", name="author", property_type="concept_instance",
            required=True, target_concept=author_concept
        )

    with handle.transaction() as created:
        frank = handle.create("Author", name="Frank Herbert", born=1920)
        dune = handle.create("Book", name="Dune", title="Dune", pages=412,
                             author=frank)
        shelf = handle.create("Folder", name="Reading")
        folders.add(shelf, dune)
    created_change = created.change_number

    Book = handle.get_class("Book")
    Author = handle.get_class("Author")
    assert isinstance(dune, Book)
    assert isinstance(frank, Author)
    assert dune.author.name == "Frank Herbert"
    assert dune.pages == 412

    books = query(Book)
    found = books.where(books.title == "Dune").first()
    assert instance_id(found) == instance_id(dune)

    large_books = books.where(books.pages >= 400)
    print([book.title for book in large_books])
    print([entry.name for entry in folders.entries(shelf)])

    try:
        with handle.transaction():
            dune.pages = 999
            raise ValueError("Cancel this edit")
    except ValueError:
        pass
    assert dune.pages == 412

    with handle.transaction() as updated:
        dune.pages = 500
    assert updated.change_number is not None
    assert dune.pages == 500

    old = handle.at(created_change)
    old_dune = old.get(instance_id(dune))
    assert old_dune.pages == 412
    assert old_dune.author.name == "Frank Herbert"
    print(old.get_version())
    return {"book_id": instance_id(dune), "author_id": instance_id(frank), "created_change": created_change, "updated_change": updated.change_number}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--backend", required=True, choices=("reference",),
                        help="explicit provider selection; native adapter qualification is separate")
    parser.parse_args()
    from gyldan import ObjectHandle
    from gyldan_testing import MemoryStorage

    storage = MemoryStorage()
    try:
        result = run(ObjectHandle(storage.get_handle("main")))
        print("Library generated-object workflow completed:", result)
    finally:
        storage.close()


if __name__ == "__main__":
    main()
