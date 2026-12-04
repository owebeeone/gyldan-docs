# GyldanDB documentation

<div class="hero" markdown="1">
<p class="tagline">Model your data with concepts. Keep its history. Work through explicit transactions and views.</p>

GyldanDB combines a concept-and-property model with versioned handles, ordinary
record references and native storage. This development edition brings the
Python, command-line and C++ documentation together.
</div>

## Start with a working path

| Your goal | Start here |
| --- | --- |
| Use generated Python classes | [Python quickstart](getting-started/python.md) |
| Use a terminal | [CLI quickstart](getting-started/cli.md) |
| Learn by building something | [Library tutorial](tutorials/library.md) |
| Use generated Python classes and queries | [Object-layer tutorial](tutorials/object-layer.md) |
| Store binary data and query it | [Bytes tutorial](tutorials/bytes-queries.md) |
| Build a lens or keep a UI query current | [Graph queries and watches](reference/active-queries.md) |
| Evolve an existing concept | [Python migrations tutorial](tutorials/schema-migrations.md) |
| Integrate C++ components | [C++ package reference](reference/cpp.md) |
| Diagnose a database | [Operational guide](operations/opening-databases.md) |

## Work with generated Python classes

Application examples use YIDL-generated classes through `ObjectHandle`.
This short example creates a native database and wraps its Core Py handle:

```python
from gyldan import ObjectHandle, query
from gyldan_shared import Catalog

with Catalog("./data").create("library") as database:
    handle = ObjectHandle(database.get_handle("main"))
    with handle.transaction():
        book = handle.create("concept", name="Book")
        book.properties["title"] = handle.create(
            "property", name="title", property_type="string", required=False
        )
    with handle.transaction():
        dune = handle.create("Book", title="Dune")
    Book = handle.get_class("Book")
    books = query(Book)
    assert books.where(books.title == "Dune").first().title == "Dune"
```

The [Library tutorial](tutorials/library.md) extends this flow with authors,
references, folders, history and native reopening. The [interface guide](interfaces.md)
also shows how to select an in-memory reference provider explicitly.
Fresh native creation requires a supported platform and filesystem; see
[platform capabilities](operations/platforms.md).

## A small command-line example

On a platform with supported native database creation:

```sh
gyldan-shared --catalog ./data create library
gyldan-shared --catalog ./data --database library define Book --properties '{"title":"string"}'
gyldan-shared --catalog ./data --database library add Book --values '{"title":"Dune"}'
gyldan-shared --catalog ./data --database library list Book
```

Every modifying command commits a transaction. Every command opens and closes
its own session. [Installation](getting-started/installation.md) explains wheels,
source builds and platform capabilities.

## Know which interface you are using

The primary application interface is `gyldan.ObjectHandle`, with YIDL-generated
classes, attributes, query expressions and folder helpers over Core Py. Shared's
native provider supplies that interface over real files. A lower-level
dictionary scripting API and CLI are also available. Each example names its
actual provider; an in-memory reference provider is selected explicitly.

The C++ Engine owns model semantics. Memory and Shared assemble it with different
storage services. The [architecture tour](architecture/overview.md) explains how
the value, storage, file and model repositories fit together.

## Read with the source checkpoint in view

These pages describe a development system. Feature availability and qualification
are recorded in [status](releases/status.md), [platform capabilities](operations/platforms.md)
and the [documentation edition](edition.md). Logical replay and controlled-fault
tests are distinct from physical power-cut guarantees.

API references and source excerpts are generated from bundled, pinned member
revisions. The [source inventory](reference/sources.md) identifies those revisions.
The site can be rebuilt without checking out the other private repositories.
