# Core–Query binding API

Core uses Query directly. `Condition`, `Look`, `Test` and `Bound` are aliases
of Query's `BasicCondition`, `BasicLook`, `BasicTest` and `BasicBound`, configured
with `core::QueryBinding`. Kind enums and inclusion flags are shared too. There
is one owning condition tree and one evaluator; no conversion tree is built.

Include `<gyldan/core/condition.h>` or `<gyldan/core/core.h>` and link
`gyldan::core`. CMake propagates Query, Base, BigInt and Query's KeyEncoding
dependency, including through the installed package.

```cpp
namespace c = gyldan::core;
const auto wanted = c::Conditions::leaf("count",
    c::Conditions::in_range(
        c::Conditions::inclusive(c::Value::integer(c::NumericCodec::integer(5))),
        std::nullopt));
// reader borrows values from the caller's captured view.
const bool matches = c::evaluate_condition(wanted, reader);
```

## Construction and errors

`Conditions` is a stateless factory facade returning the actual Query types.
It supplies `single_value`, `any_entry`, `entry`, `inclusive`, `exclusive`,
`equals`, `one_of`, `in_range`, `exists`, both `leaf` overloads, `all_of`,
`any_of` and `negation`. `leaf_test` and `entry_key` inspect by const reference.
Literals and child trees are owned. A bound alone is an owning value/inclusion
pair; validation happens when the range test is constructed.

These factories and `evaluate_condition` translate Query refusals into Core's
named errors. Calling the aliases' native factories, such as `Test::equals`,
uses Query's native error API. Wrap other direct Query operations with
`with_query_errors([&] { ... })` when a Core error boundary is required. The
wrapper preserves reference/void returns and propagates unrelated failures,
including reader failures and allocation errors.

| Query reason | Core reason |
| --- | --- |
| `empty_property` | `ValueFault::empty_property_name` |
| `no_entry_key` | `ValueFault::no_entry_key` |
| `no_order` | `ValueFault::nan_condition_value` |
| `unordered_range` | `ValueFault::unordered_condition_range` |
| `mixed_bounds` | `ValueFault::mixed_condition_bounds` |
| `not_leaf` | `StateFault::condition_not_leaf` |
| `not_entry_look` | `StateFault::look_not_entry` |
| `scan_required` | `StateFault::query_scan_required` |

Empty properties, no-key entry looks, NaN literals, unordered range bounds and
incompatible bound kinds are rejected during construction. An empty membership
list or reversed range simply matches nothing. Factory validation is independent
of backend/schema validation, which a future provider must perform before reads.

## Values and predicate semantics

`BasicQueryBinding<Traits>` uses `BasicValue<Traits>` and `BasicKey<Traits>`.
`BasicCondition<Traits>`, `BasicLook<Traits>`, `BasicTest<Traits>`,
`BasicBound<Traits>` and `BasicConditions<Traits>` support the same substitution.
The bigint collaborator additionally supplies exact `compare(double)` returning
a comparison category, alongside `to_int64`, `sign`, equality and ordering.
Comparisons inspect bigints by reference without copying them or converting a
large integer to a rounded double. Alternate integer traits must remain
compatible with Core's typed `NumericCodec` boundary; this is not a new numeric
representation protocol.

Integer, real and bigint predicates use exact mathematical comparison across
those kinds. Booleans and text are separate ordered classes. Explicit null and
reference values support equality/membership/existence, not ranges. A reference
matches only the same optional target: a null reference, a nil-UUID target and
explicit null remain distinct. Missing slots fail leaf tests, including exists.
Negation complements that result and can therefore match a missing slot.

Stored NaNs exist but never match equality, membership or range predicates;
NaN condition literals are rejected. Signed zero compares numerically equal.
These rules do not change Core's stored identity: numeric kinds remain distinct,
and real identity retains the IEEE bits. Text comparison uses its existing
byte-preserving representation; invalid UTF-8 policy is not settled here.

## Borrowed slot readers

A caller-supplied reader provides:

```cpp
const Value* single(std::string_view property) const;
const Value* entry(std::string_view property, const Key& key) const;
template<class Predicate>
bool any_entry(std::string_view property, const Predicate& predicate) const;
```

A null pointer means absence. An explicit-null or null-reference value has a
non-null pointer. `any_entry` tests keyed entries only, excluding the no-key
single slot. Different any-entry leaves may match different entries. Key lookup
must use Core key identity, including normalized small/big integer keys and the
separation of boolean, integer and real keys. Readers return borrowed pointers
and can inspect slots without assembling a property map.

The provider owns and pins the captured view and selected values for each call.
This binding supplies no transaction, schema capture, defaults or cursor lifetime.
Query algorithms may call a reader repeatedly; they do not take its ownership.

## Planning and execution

Use the same configured tree directly with `query::plan`, `scan` and
`execute_filtered`. The default generic planner produces a marked superset;
exact Core-domain interval lowering is a future optimization. A complete index
must represent every owner, including missing/unrepresentable property values.
`execute_filtered` evaluates the original tree and deduplicates candidate owners.
A sparse index requires an explicit scan over the complete owner universe;
index traversal refuses such a scan-only plan. Claiming complete coverage for a
sparse index would lose results and violates the Query contract.

No new physical null-reference encoding is invented. Storage adapters, optimized
interval lowering and pinned database cursors remain separate work.
