# Implemented foundation API

This is the first implementation slice, not the complete Core contract.

| Header | Public surface |
| --- | --- |
| `numbers.h` | `IntegerValue`, `ListPosition`, configurable-width `BasicChangeNumber`, `ChangeNumber`, `OperationNumber`, `ModelFormatVersion`, `BuiltinManifestVersion`; named codec boundaries |
| `errors.h` | `KeyError/KeyFault`, `ValueError/ValueFault`, `StateError/StateFault`, `WriterBusy`, commit-outcome identities; corruption remains `base::Damaged` |
| `traits.h` | `FoundationTraits` supplies UUID, bigint, integer and text types to `BasicValue` and `BasicKey` |
| `value.h` | Owning factories, checked inspection, exact kind/content identity and strong-guarantee assignment |
| `key.h` | No-key/flag/index/integer/real/text factories; canonical integer inspection, numeric within-kind and UTF-8-compatible text order |
| `hash.h` | Standard-compatible runtime value/key hashes; no persistence guarantee |
| `identities.h` | Ordered `LayerChange`/`Version`; invariant-preserving transaction outcomes |
| `types.h` | Exact property type names and named handle/required/pinning/transaction states |
| `definition.h` | Owning property-reference, initial-property, definition and reading metadata values; no schema engine |
| `builtins.h` | Compile-time UUID and metadata tables; fresh owning logical bootstrap instances; no change numbering |

Use `NumericCodec::integer` and `NumericCodec::position` only at a numeric
boundary. `Value::integer` takes `IntegerValue`; `Key::index` takes `ListPosition`.
`Key::as_index` returns an optional typed integer: a wide integer yields no
small representation, while a noninteger key raises `wrong_key_kind`.
`Value::as_reference` returns the optional UUID target and refuses nonreferences.
`Value::bytes` owns a `base::Bytes` payload. `is_bytes()` distinguishes
this kind and `as_bytes()` returns its bytes through a const reference.
The property type name is `bytes`. Identity and hashing use the exact octets,
and an empty payload remains present.

An alternate key integer binding is a signed named type supported by
`NumericCodec`. Position and bigint inputs use that type when its
representation can hold the value. A narrower binding keeps out-of-range
values in the bigint arm, with the same equality and ordering by value.

The traits bigint contract is the existing BigInt factory, `to_int64`, `sign`,
comparison and text-export surface; comparison of normalized small/wide keys
uses sign and references rather than constructing/copying bigints. Value and key
assignment copy to a temporary before a nonthrowing swap; traits payloads must
be nonthrowing movable/swappable. A failing copy retains the prior valid value.
A substituted bigint fixture exercises this contract in the unit suite.

PropertyDefinition is the owning full metadata DTO described by the design,
rather than the older proposed attachment-only pair in the requirements sketch.
It imposes no unresolved attachment-name, merge or reference-target policy.
Version construction refuses empty or repeated layers but cannot validate a
backend's ancestry, existence or causal historical rules. The builtin helpers
assign no counters; provider bootstrap commits as root change 1 under CORE-77.
Instance deletion, threading, merge and cross-layer listing policies are not
chosen by these foundation helpers.

Float value identity is bit identity; key real identity normalizes signed zero
and rejects NaN. Predicate numeric comparison belongs to Query, including its
bigint/float semantics; Core does not duplicate that evaluator. Text preserves
arbitrary bytes. Only valid UTF-8 has settled cross-language code-point ordering;
invalid native key text currently uses unsigned byte order, with language policy
still open. Hashes of large integers may allocate for their exported value.

The build now links Base, BigInt and Query. The [shared condition binding](QUERY_BINDING_API.md)
adds configured Query aliases, Core-facing factories, exact numeric predicate
comparison and named error translation without another AST or evaluator.
The later [provider API](PROVIDER_API.md), [history API](HISTORY_API.md) and
[record codec](RECORD_ENCODING.md)
are now implemented separately from this original foundation slice. Concrete
database behavior remains outside Core.

The portable `fixtures/builtins.v1.json` fixture is derived from CORE-92/93 and
checked against the compiled tables by a test-only exporter and a standard-library
Python comparison. Python clients need no C++ extension to read this fixture.
