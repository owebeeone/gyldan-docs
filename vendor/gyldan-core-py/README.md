# gyldan-core-py

Providers can expose the optional `LoggingControl` capability through
`StorageIf.logging_control()`. Its default is `None`, preserving providers that
have no native diagnostic output. The capability defines enable, directory
selection, threshold changes, disable and terminal shutdown; implementation,
environment policy and exit cleanup stay in the selected Python plugin.
It does not load a backend or create a Python logging thread.

Pure Python 3.12+ model interfaces, immutable values, named errors and reusable
provider conformance tests. Runtime dependencies: the standard library only.
This package contains no database implementation.

```python
from gyldan_core import PropertyType, PropertyValue

value = PropertyValue(2 ** 300, PropertyType.BIGINT)
```

`PropertyValue` equality preserves the type, numeric alternative and float bits.
Numeric query equality is deliberately different. `PropertyKey` distinguishes
boolean, integer, float and text keys; NaN keys are refused.

Providers implement the ABCs in `gyldan_core.interfaces`. To run the reusable
pytest cases, subclass `gyldan_core.conformance.cases.ModelCases` in a test class
and supply a `storage_factory` fixture returning a callable that creates a store.
Importing `gyldan_core` does not import pytest or a provider.

See [implementation notes](dev-docs/IMPLEMENTATION.md) for the delivered API,
validation and unresolved contract boundaries.

The shared Query vocabulary is in `gyldan_core.query`. See the
[object-layer API](dev-docs/OBJECT_LAYER_API.md) for combined readings, tagged
keys, snapshots, runtime membership and provider obligations.

The [catalogue and history API](dev-docs/CATALOG_AND_HISTORY_API.md) defines
folder-bound create/list/open, explicit per-layer history, ordered parents and
explicit merge destinations. `LayerCases` and `QueryCases` use the same
`storage_factory`; folder providers also run `CatalogCases` with a
`catalog_factory`. Core Py implements the contract and selector logic, while
Test Py supplies a file-free `MemoryCatalog` provider.
