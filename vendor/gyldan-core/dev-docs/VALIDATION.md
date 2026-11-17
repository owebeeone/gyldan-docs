# Foundation validation

This records the original foundation slice. For the current shared condition
binding and expanded 40-check suite, see [binding validation](QUERY_BINDING_VALIDATION.md).

17 November 2026. Validation of the implemented Core foundation, not a complete
Core database or Query integration. No remote scratch directories were copied.
GCI used the same working-source snapshot and explicit Base/BigInt/Testing
source bundles for every target, with incremental caches outside the workspace.

## Final parallel GCI matrix

| Environment | Verified compiler | Configurations | Result |
| --- | --- | --- | --- |
| Linux x86-64 (WSL), GCC | GNU 14.3.0 | Debug + Release | 30/30 each |
| Linux x86-64 (WSL), Clang | Clang 18.1.8 | Debug + Release | 30/30 each |
| ARM64 Linux (Raspberry Pi) | GNU 14.2.0 | Debug + Release | 30/30 each |
| macOS arm64 | AppleClang 21.0.0.21000099 | Debug + Release | 30/30 each |
| macOS x86-64 (Rosetta on Apple Silicon) | AppleClang 21.0.0.21000099 | Debug + Release | 30/30 each |
| Windows 11 x64 | MSVC 19.44.35228.0 | Debug + Release | 30/30 each |
| Windows 10 x64 | MSVC 19.33.31630.0 | Debug + Release | 30/30 each |

A separate Clang 18.1.8 Debug profile passed all 30 checks with AddressSanitizer
and UndefinedBehaviorSanitizer enabled, including package/source consumers.
That is 15 passing configurations and 450 top-level CTest executions. The
macOS x86-64 profile is emulated validation, not a native Intel Mac result.
Filesystem-specific duplicate profiles were not needed for this in-memory,
header-only foundation. This report records actual GCI runs, not GitHub Actions
runs or unconfigured compiler versions.

Each configuration includes 26 semantic cases, one source-rule check, one
portable-manifest comparison and two separate two-translation-unit consumers
(`add_subdirectory` and installed `find_package`). Every public header also
compiles as an independent translation unit. Consumer builds disable Core tests
and require no test-library or GoogleTest download dependency.

Coverage includes kind identity and checked extraction, arbitrary text bytes,
signed zero and distinct/signaling NaN payloads, int64/wide integer key
normalization, zero-copy bigint key comparison, failing-copy strong guarantees,
hash agreement, narrowed counter exhaustion, ordered ancestry and named refusals,
all exact builtin UUIDs and their complete metadata/attachment graph. The
portable JSON fixture independently checks the compiled builtin tables.

Tested snapshot SHA-256:
`78b6914b41f8ff3fd7240d08841cb2b768da689150cbfa6b9fed704d4bdae47d`.
Production headers, test sources, build metadata, fixtures and README were
compared byte-for-byte with the archived tested snapshot. This validation
report and the implementation-status note were added after those runs.
Private login details, host identifiers and cache/log paths remain outside
repository documentation.

## Scope and remaining work

The exported foundation target uses Base and BigInt. The approved full Core
contract also uses Query, whose shared condition binding is a separate slice.
No handle/storage implementation, generated Taut record codec, query evaluator,
transaction engine, persistence layer or backend conformance is claimed here.

Float model identity is bitwise; Query numeric predicates remain Query's
responsibility. Valid UTF-8 key ordering is code-point compatible. Invalid native
text is preserved and currently byte-ordered, while cross-language invalid-text
policy remains open. Historical Version construction checks structural shape
only; real ancestry/causality validation belongs to the backend. Bootstrap
fixtures assign no transaction change number or unresolved merge/schema policy.
