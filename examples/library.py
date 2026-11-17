"""Run the generated-class Library with an explicitly selected provider.

Fresh native database:
  python examples/library.py --backend shared --path ./library-data --database library
Prepared empty native database:
  python examples/library.py --backend shared --path ./data --database empty --existing
In-memory reference demonstration:
  python examples/library.py --backend reference

The Shared path writes real files and verifies generated objects after reopening.
The reference path is explicit and never a fallback for a native failure.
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
    return {"book_id": instance_id(dune), "author_id": instance_id(frank), "folder_id": instance_id(shelf), "created_change": created_change, "updated_change": updated.change_number}


def verify_reopened(handle, result):
    from gyldan import folders, instance_id, query

    Book = handle.get_class("Book")
    dune = handle.get(result["book_id"])
    shelf = handle.get(result["folder_id"])
    assert isinstance(dune, Book)
    assert dune.pages == 500
    assert dune.author.name == "Frank Herbert"
    assert handle.at(result["created_change"]).get(result["book_id"]).pages == 412
    assert [instance_id(entry) for entry in folders.entries(shelf)] == [result["book_id"]]
    books = query(Book)
    assert instance_id(books.where(books.title == "Dune").first()) == result["book_id"]
    print("Reopened generated Book:", dune.title, dune.pages, dune.author.name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--backend", required=True, choices=("shared", "reference"),
                        help="explicit provider selection; native failures never select memory")
    parser.add_argument("--path", help="native catalog directory; required for shared")
    parser.add_argument("--database", default="library", help="native database name")
    parser.add_argument("--existing", action="store_true",
                        help="open a prepared empty native database instead of creating one")
    args = parser.parse_args()
    if args.backend == "shared" and args.path is None:
        parser.error("--backend shared requires --path")
    if args.backend == "reference" and (args.path is not None or args.existing):
        parser.error("--path and --existing apply only to --backend shared")
    from gyldan import ObjectHandle

    if args.backend == "reference":
        from gyldan_testing import MemoryStorage
        storage = MemoryStorage()
        try:
            result = run(ObjectHandle(storage.get_handle("main")))
            print("Reference Library completed (not persistent):", result)
        finally:
            storage.close()
        return

    from gyldan_shared import Catalog
    catalog = Catalog(args.path)
    session = (catalog.open(name=args.database) if args.existing
               else catalog.create(args.database))
    with session as database:
        database_id = database.database_id()
        result = run(ObjectHandle(database.get_handle("main")))
    with catalog.open(database_id=database_id, read_only=True) as database:
        verify_reopened(ObjectHandle(database.get_handle("main")), result)
    print("Native Library persisted:", database_id, result)


if __name__ == "__main__":
    main()
