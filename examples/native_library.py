"""Create and reopen the native Library tutorial in a fresh catalog directory.

Usage: python examples/native_library.py /path/to/fresh-catalog
Requires an installed gyldan-shared-py wheel and supported native creation.
The database is retained after the example; rerunning the same name refuses it.
"""
import argparse
from pathlib import Path


def main(path):
    from gyldan_shared import Catalog

    catalog = Catalog(path)

    with catalog.create("library") as database:
        database_id = database.database_id()
        handle = database.get_handle("main")

        # FolderEntry and Folder are ordinary concepts. Install them once.
        with handle.transaction():
            handle.install_folders()

        # Schema is transactional data, with explicit reference targets.
        with handle.transaction():
            handle.define_concept("Author", {"born": "number"},
                                  extends=("FolderEntry",))
            handle.define_concept("Book", {
                "title": {"property_type": "string", "required": True},
                "pages": "number",
                "author": {
                    "property_type": "concept_instance",
                    "required": True,
                    "target_concept": "Author",
                },
            }, extends=("FolderEntry",))

        with handle.transaction():
            frank = handle.create_record("Author", {
                "name": "Frank Herbert", "born": 1920,
            })
            dune = handle.create_record("Book", {
                "name": "Dune", "title": "Dune", "pages": 412,
                "author": {"$ref": frank},
            })
            reading = handle.create_record("Folder", {"name": "Reading"})
            handle.add_to_folder(reading, dune)
        first_data_change = handle.last_commit

        # An exception in the body cancels these pending edits.
        try:
            with handle.transaction():
                handle.set(dune, "pages", 999)
                raise ValueError("Cancel this edit")
        except ValueError:
            pass
        assert handle.record(dune)["properties"]["pages"] == 412

        with handle.transaction():
            handle.set(dune, "pages", 500)
        updated_at = handle.last_commit
        assert handle.record(dune)["properties"]["pages"] == 500
        assert handle.at(first_data_change).record(dune)["properties"]["pages"] == 412

        print("Database:", database_id)
        print("Book:", dune)
        print("Data changes:", first_data_change, updated_at)

    # The first session is now closed. These are new native session/handle objects.
    with catalog.open(database_id=database_id, read_only=True) as database:
        handle = database.get_handle("main")
        current = handle.record(dune)
        author_id = current["properties"]["author"]["$ref"]
        assert handle.record(author_id)["properties"]["name"] == "Frank Herbert"
        assert current["properties"]["pages"] == 500

        old = handle.at(first_data_change)
        assert old.record(dune)["properties"]["pages"] == 412
        print("Books:", handle.records("Book"))
        print("Versions:", tuple(handle.versions()))

        # Read the entire folder traversal through one committed view.
        view = handle.at(handle.change)
        for membership in view.record(reading)["keyed"].get("entries", []):
            print("Reading:", view.record(membership["value"]["$ref"]))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path, help="fresh catalog directory for the library database")
    main(parser.parse_args().path)
