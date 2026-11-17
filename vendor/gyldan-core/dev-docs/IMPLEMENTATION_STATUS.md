# Implementation status

17 November 2026. The Core package now implements its foundation, shared Query
binding, model-only provider API, owned query and history facades, generated logical
record/commit codec and reusable conformance suite. The [package validation](PACKAGE_VALIDATION.md) records 50 checks across all
15 GCI configurations (750 CTest executions) for the earlier package slice.
The subsequent guarded history additions passed all 53 local GNU 14.3.0 Debug
checks, including source/installed consumers; their full backend/platform
qualification remains part of Engine/Memory validation. The concrete database is
implemented by Engine and the Memory/Shared assemblies, not by Core.

| Area | Delivered | Acceptance boundary |
| --- | --- | --- |
| Values, keys, quantities, errors, logical identities, builtins | Owning C++ types and portable fixtures | Foundation and Query platform reports remain applicable to those slices. |
| Query binding | Query-owned AST configured with Core types; error boundary | Optimized physical interval lowering is an Engine/Query optimization. |
| Storage and handles | Shared value facades, substitutable pure-virtual provider seams | Provider implements reads/writes/transactions, pinning, guards and recovery. |
| Cursors and metadata | Owned matching/schema view identities, descriptors, guarded results, unique stable-view cursor contract | Provider captures membership, pending edits and complete schema closure. |
| Logical records | Single Taut schema, generated C++ types, owning adapters, bounded canonical decoding, all record kinds and commit decisions | Provider validates database topology and applies recorded effects without fresh decisions. |
| Conformance | 16 registered reusable backend cases; every test body compiled, including a 1,000-step oracle run | Must execute against concrete worlds; Core has no conforming backend to register. |
| External tooling | Pinned Taut regeneration, independent Python wire vectors, MIT runtime notices | One compiled foundation owner is required; Core adapters remain header-only. |

The distinction matters: package implementation is delivered, but the complete
CORE-70/71/72 behavioral acceptance gate has **not** passed without a provider.
Engine/Memory implementation and binding work is in progress; final backend
acceptance must come from their actual captured GCI source and provider-world
reports. A Core seam test double is not a substitute for that acceptance.

Engine/Memory owners must instantiate
`conformance::CoreConformance` with its World, then add fault-capability worlds
for read-only sessions, writer contention, fork rejection, stale retained reads,
rebuild gating and recovery/outcome lookup. Those are required provider tests,
not capabilities implemented by this model package.

Bootstrap numbering is settled by CORE-77: root creation is unnumbered,
ordinary recorded bootstrap is root change 1, and the first changing user
commit is change 2. Engine/Memory must apply this rule to initialization,
capture/replay and their backend conformance runs. Child creation during the
parent's open transaction is also settled: refuse both modes by transaction_open
before effects, preserving the pending transaction (CORE-21, resolved decision 8).

Receiver-local transaction navigation and owned captured item-history facades
are also implemented under CORE-147/148; see [history API](HISTORY_API.md).
Engine supplies their recorded-visibility reconstruction and backend tests.
Known noncommitted staging I/O recovery is settled by CORE-149: restore live
instances/wrappers to the transaction-start view, report the failure at end,
and permit a new transaction in the same open session after internal writer
recovery. See [the recovery contract](STAGING_IO_RECOVERY.md); provider and
wrapper fault tests must still prove it.
Other requirements decisions (merge/schema policy, listing order and threading
beyond the fixed-view minimum) remain explicit. This implementation exports seams without resolving those
policies by accident. See [provider API](PROVIDER_API.md),
[record encoding](RECORD_ENCODING.md), and the authoritative
[requirements](REQUIREMENTS.md).
