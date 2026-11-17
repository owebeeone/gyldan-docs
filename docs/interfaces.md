# Choose an interface

| Interface | Useful for | Present boundary |
| --- | --- | --- |
| `gyldan.ObjectHandle` | YIDL-generated Python classes, attributes, query expressions, collections and `gyldan.folders` | Primary application interface over a compatible Core Py provider; Shared's complete adapter is being connected |
| `gyldan_shared.Catalog` and checkpoint `NativeHandle` | Native file-backed database creation/opening and lower-level dictionary operations | The bundled scripting checkpoint predates the complete Core Py adapter |
| `gyldan-shared` | Native catalog and record operations from a terminal or scripts | JSON-oriented commands; no general query-expression, child-creation or merge commands |
| C++ Core/Engine | Embedding the model, provider integration and full lower-level operations | Use the exact public package interfaces and owner requirements |
| C++ Memory | A heap-backed database using Engine | No disk durability or native crash-recovery guarantee |
| C++ Shared | Native file-backed assembly using Engine and native providers | Platform capabilities and source-qualified native acceptance still apply |

## Native scripting

```python
from gyldan_shared import Catalog

with Catalog("./data").open(name="library") as database:
    handle = database.get_handle()
    print(handle.records("concept"))
```

The bundled checkpoint's `NativeHandle.record()` returns plain dictionaries
with explicit reference and bigint tags. It is the low-level scripting surface,
documented separately from the application-facing generated classes. Its folder
helpers create ordinary FolderEntry/Folder concepts and keyed references.

## Generated objects

```python
from gyldan import ObjectHandle
from gyldan_testing import MemoryStorage

handle = ObjectHandle(MemoryStorage().get_handle("example"))
```

The [Library tutorial](tutorials/library.md) and
[object-layer guide](tutorials/object-layer.md) use this verified provider
explicitly. They require `gyldan-python` and `gyldan-test-py` in addition to Core
Py. The reference provider is intentionally in memory.

The intended native connection is `ObjectHandle(database.get_handle("main"))`
once that Shared database and handle implement the compatible Core Py protocols.
The current bundled Shared scripting checkpoint is not that adapter. Promote
the native connection into runnable examples when the binding owner's exact
source passes its Core Py/object-layer conformance and example tests. Do not
claim native persistence by substituting `MemoryStorage` automatically.

## Folders and directories

A catalog directory is a filesystem location. A Gyldan Folder is a concept
instance containing record references. Its membership can form a graph and does
not rename, move or delete native files. See [folders](concepts/folders.md).
