# Install Gyldan

The native Shared package provides a file-backed database, Python scripting
handles and the `gyldan-shared` command. Use Python 3.12 or newer. A native wheel
must match your Python version, operating system and processor architecture.

## Install a supplied wheel

Create a virtual environment so its Python interpreter and command-line tools
belong together:

```sh
python -m venv .venv
```

Activate it with `. .venv/bin/activate` on a POSIX shell, or
`.venv\Scripts\Activate.ps1` in PowerShell. Install the supplied Core Py and
Shared wheels, plus the matching gyldan-python object-layer wheel:

```sh
python -m pip install /path/to/gyldan_core_py-0.1.0-py3-none-any.whl
python -m pip install /path/to/gyldan_shared_py-WHEEL_FOR_YOUR_PLATFORM.whl
python -m pip install /path/to/gyldan_python-OBJECT_LAYER_WHEEL.whl
python -m gyldan_shared --help
```

The filenames above are placeholders for actual release artifacts. Do not
rename a wheel to make its platform tag match. If your configured package index
contains these distributions, installation can instead use:

```sh
python -m pip install gyldan-shared-py gyldan-python
```

This documentation does not assert that every development revision has a
published package-index release. Select artifacts from the release you intend
to use.

## Build from the workspace

A source build needs a C++23 compiler, CMake 3.25 or newer and Python development
headers. The `gyldan-wz` workspace supplies the sibling C++ repositories. From
the workspace root:

```sh
python -m pip install ./gyldan-core-py ./gyldan-python
python -m pip install ./gyldan-shared-py
```

The Python package uses scikit-build-core to build the native extension. If
dependency sources are elsewhere, pass their absolute workspace path:

```sh
python -m pip install ./gyldan-shared-py -Ccmake.define.GYLDAN_DEPENDENCY_ROOT=/absolute/path/to/gyldan-wz
```

An installed `gyldan-shared` CMake package can also supply the native dependency;
configure `CMAKE_PREFIX_PATH` for that installation. A source-only copy of the
Python wrapper is insufficient for native database operations.

## Check the installation

```sh
gyldan-shared --help
python -m gyldan_shared --help
python -m pip check
```

The two command forms are equivalent. If the first is unavailable but the
second works, check that your virtual environment's scripts directory is on
`PATH`. Help runs without opening a database or loading its native extension.
An actual open/create operation also checks that the extension can be imported.

## Windows creation and the qualified baseline

The qualified Core Py adapter baseline includes expected Windows fresh-creation
refusals. Strict fresh creation on Windows requires a separately qualified NTFS
build; ReFS and unqualified routes retain the native capability refusal by
default. Opening
prepared native databases qualifies generated-object behavior without proving
fresh creation. See [platform capabilities](../operations/platforms.md) for the
baseline and newer-build evidence boundaries.

A capability refusal can expose `operation == "sync_folder"` and
`unsupported_capability == True`. No flag weakens durability silently: the
only opt-in is explicit best-effort creation on local ReFS, which reports
`creation_warnings` (see [Windows ReFS](../operations/windows-refs.md)).
Otherwise use a supported creation route, and do not infer a portable backup procedure
from copying arbitrary live files.

## The generated-object interface

`gyldan.ObjectHandle` supplies YIDL-generated classes, attributes, reference
objects and query expressions. Shared's native session implements the Core Py
contract needed by that facade:

```python
from gyldan import ObjectHandle
from gyldan_shared import Catalog

with Catalog("./data").open(name="library") as database:
    objects = ObjectHandle(database.get_handle("main"))
```

Install gyldan-python and its YIDL/Astichi runtime dependencies. That package
ships its compiled template assembly; applications do not need to compile a
Book-specific YIDL file before constructing an ObjectHandle.

Start with the [Python quickstart](python.md) and [Library tutorial](../tutorials/library.md).
The native handles also retain dictionary-oriented scripting methods for the
CLI and diagnostic workflows; see [Native Library](../tutorials/native-library.md).

For an explicitly selected in-memory reference demonstration, install
`gyldan-test-py` too. It remains test support, never an automatic fallback when
native opening fails:

```sh
python -m pip install ./gyldan-test-py
python examples/library.py --backend reference
```

Run the pip command from the workspace root and the example command from a
gyldan-docs checkout. The reference example's data is not persisted to Shared files.
