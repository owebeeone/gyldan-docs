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
Shared wheels:

```sh
python -m pip install /path/to/gyldan_core_py-0.1.0-py3-none-any.whl
python -m pip install /path/to/gyldan_shared_py-WHEEL_FOR_YOUR_PLATFORM.whl
python -m gyldan_shared --help
```

The filenames above are placeholders for actual release artifacts. Do not
rename a wheel to make its platform tag match. If your configured package index
contains these distributions, installation can instead use:

```sh
python -m pip install gyldan-shared-py
```

This documentation does not assert that every development revision has a
published package-index release. Select artifacts from the release you intend
to use.

## Build from the workspace

A source build needs a C++23 compiler, CMake 3.25 or newer and Python development
headers. The `gyldan-wz` workspace supplies the sibling C++ repositories. From
the workspace root:

```sh
python -m pip install ./gyldan-core-py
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

## Database creation on Windows

The current native Files implementation refuses durable recursive-directory
creation on Windows. Shared preserves that capability refusal as an `OSError`
with `operation == "sync_folder"` and `unsupported_capability == True`.

Use a supported Linux or macOS environment for fresh creation. Windows can open
an existing compatible database. Precreating a directory with `mkdir` does not
remove the missing durability capability; the CLI has no force flag that
silently weakens it. Do not infer file-format portability from copying arbitrary
live database files between machines.

## Choose the Python interface

The primary Python application interface is `gyldan.ObjectHandle`, with
YIDL-generated classes, attributes and query expressions. For its explicitly
selected reference backend, install available wheels or the local packages:

```sh
python -m pip install ./gyldan-core-py ./gyldan-test-py ./gyldan-python
```

Those paths are relative to the workspace root. The reference provider is
in-memory test support; it is never an implicit replacement for native storage.
Start with the [Python quickstart](python.md) and [Library tutorial](../tutorials/library.md).

`gyldan-shared-py` exports Catalog and a verified native scripting interface with
dictionaries/tagged scalar values. Its complete generated-object provider
connection is being integrated; use only the adapter qualified by your chosen
release. The [native scripting tutorial](../tutorials/native-library.md) and
[CLI quickstart](cli.md) show the current file-backed operations independently.
