# Choose an interface

| Interface | Useful for | Present boundary |
| --- | --- | --- |
| `gyldan.ObjectHandle` | YIDL-generated Python classes, attributes, query expressions, collections and `gyldan.folders` | Primary application interface; wrap Shared's native Core Py handle with `ObjectHandle(database.get_handle("main"))` |
| `gyldan_shared.Catalog` | Native file-backed database creation/opening | Sessions implement Core Py storage and return compatible `CoreHandle` objects |
| `gyldan_shared.NativeHandle` | Lower-level dictionary scripting | Retained compatibility facade; use the object layer for generated classes |
| `gyldan-shared` | Native catalog and record operations from a terminal or scripts | JSON-oriented commands; no general query-expression, child-creation or merge commands |
| C++ Core/Engine | Embedding the model, provider integration and full lower-level operations | Use the exact public package interfaces and owner requirements |
| C++ Memory | A heap-backed database using Engine | No disk durability or native crash-recovery guarantee |
| C++ Shared | Native file-backed assembly using Engine and native providers | Platform capabilities and source-qualified native acceptance still apply |

## Native scripting

```python
from gyldan_shared import Catalog

with Catalog("./data").open(name="library") as database:
    handle = database.get_handle("main")
    print(handle.records("concept"))
```

The compatibility scripting methods return plain dictionaries with explicit
reference and bigint tags. This surface is documented separately from the
application-facing generated classes. Its folder helpers create ordinary
FolderEntry/Folder concepts and keyed references.

## Generated objects

```python
from gyldan import ObjectHandle
from gyldan_shared import Catalog

with Catalog("./data").open(name="library") as database:
    handle = ObjectHandle(database.get_handle("main"))
    Book = handle.get_class("Book")
```

The [Library tutorial](tutorials/library.md) uses this native connection and
verifies persisted data after reopening. The Core Py adapter baseline has
completed its platform qualification; see [status](releases/status.md) for
the exact evidence and Windows creation boundary.

For an isolated in-memory example, install `gyldan-test-py` and explicitly select
its reference provider:

```python
from gyldan import ObjectHandle
from gyldan_testing import MemoryStorage

handle = ObjectHandle(MemoryStorage().get_handle("example"))
```

The [object-layer guide](tutorials/object-layer.md) includes this option. It
does not persist data after the reference storage is discarded.

## Folders and directories

A catalog directory is a filesystem location. A Gyldan Folder is a concept
instance containing record references. Its membership can form a graph and does
not rename, move or delete native files. See [folders](concepts/folders.md).
