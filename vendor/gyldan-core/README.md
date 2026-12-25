# gyldan-core

C++23 model API and logical record package: owning values and keys, typed quantities,
logical UUID/version coordinates, named model errors and the exact built-in
concept/definition fixtures. The language-neutral `fixtures/builtins.v1.json`
is installed under `share/gyldan-core` and checked against the C++ manifest. Target: `gyldan::core`; umbrella:
`<gyldan/core/core.h>`.

Core depends on gyldan-base, gyldan-bigint and gyldan-query. It re-exports
Query's configured condition types, supplies owning storage/handle facades and
abstract provider seams, captured cursor metadata, generated logical record
codecs and reusable provider conformance tests. Its own code is header-only;
Taut's generated runtime has one small compiled foundation owner linked by CMake.
Concrete database behavior belongs to Engine/Memory/Shared.

Use `handle.child_by_id(uuid)` for one direct child. A UUID outside the
parent's registry raises `KeyFault::unknown_instance`. The default provider
searches `children()`. Providers may override this operation to avoid
opening unrelated siblings.

See the [provider API](dev-docs/PROVIDER_API.md),
[captured history API](dev-docs/HISTORY_API.md),
[record encoding](dev-docs/RECORD_ENCODING.md),
[Query binding](dev-docs/QUERY_BINDING_API.md) and
[implementation status](dev-docs/IMPLEMENTATION_STATUS.md) and
[package platform validation](dev-docs/PACKAGE_VALIDATION.md).

```cpp
#include <gyldan/core/core.h>
namespace c = gyldan::core;
const auto value = c::Value::integer(c::NumericCodec::integer(5));
const auto key = c::Key::index(c::NumericCodec::position(5));
const auto fixtures = c::builtins::instances();
```

Values distinguish int64, real, bigint, boolean, text, bytes, explicit null
and reference. Float identity preserves every IEEE binary64 bit. A null
reference and a reference to a nil UUID are distinct. `Value::bytes` owns
the supplied `base::Bytes` and preserves every byte, including zero. An empty
byte string is a present value. Text values also retain their original bytes.
The `handle` property type stores a handle UUID as text. The schema identifies
it as a database handle, so clients can resolve it in the owning database.
Key integers normalize to int64 when representable; `as_index()` returns a typed
`IntegerValue`, and `as_large_integer()` inspects wide values without copying.
Use `NumericCodec`/`ChangeNumberCodec` at external integer boundaries; ordinary
interfaces expose named quantities rather than representation getters.

Keys order no-key, boolean, integer, real, text. Real keys reject NaN and
normalize negative zero. Unsigned byte order agrees with code-point order for
valid UTF-8. Invalid native text is retained byte-for-byte and currently compares
by unsigned bytes; the cross-language meaning of invalid UTF-8 is still an open
policy, not a promise of Python Unicode interoperability. Runtime hash adapters
are not a persistent encoding; bigint hashing/export can allocate.

The built-in manifest exports 13 logical instances: two concepts and 11 shared
property definitions. The manifest helper applies no storage operations or
numbering itself; providers record its installation as root change 1 under
CORE-77. The first changing user commit is then root change 2.
`Version` validates only nonempty, unrepeated ordered layers;
existence, real ancestry and allowed historical combinations require a backend.
No cross-layer ordering is invented.

## Build and test

Use CMake 3.25+ with Base, BigInt, Query, KeyEncoding and test-only gyldan-testing installed or in the
sibling workspace. Set `GYLDAN_DEPENDENCY_ROOT` explicitly for another layout.
Tests use GoogleTest with a pinned, opt-in fetch fallback enabled by the presets.

```console
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

The release and sanitizer presets are `release` and `sanitize`. Tests include
independent header translation units, named refusals, substitute bigint/failure
fixtures, float bits, canonical keys, exact builtin identities, source rules and
separate source/installed two-translation-unit consumers.

```console
gyldan-gci --repo gyldan-core --dependency gyldan-base=gyldan-base --dependency gyldan-bigint=gyldan-bigint --dependency gyldan-query=gyldan-query --dependency gyldan-key-encoding=gyldan-key-encoding --dependency gyldan-testing=gyldan-testing --parallel
```

The command above runs from the workspace root. Each platform gets the same
working-source snapshot; machine details remain in private GCI configuration.

For an installed consumer:

```cmake
find_package(gyldan-core 0.1 CONFIG REQUIRED)
target_link_libraries(application PRIVATE gyldan::core)
```

Tests and downloads are not required by installed or `add_subdirectory`
consumers (`GYLDAN_CORE_BUILD_TESTS=OFF`). See [requirements](dev-docs/REQUIREMENTS.md),
[design](dev-docs/DESIGN.md) and the [foundation API](dev-docs/FOUNDATION_API.md).
