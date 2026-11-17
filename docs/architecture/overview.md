# Architecture tour

Gyldan implements a typed conceptual database over persistent data structures.
Engine owns the model behavior. Memory and Shared supply different storage and
service assemblies to that same Engine. The Python packages expose selected
interfaces to applications.

## The layers

| Layer | Repositories | Responsibility |
| --- | --- | --- |
| Values and algorithms | Base, Bigint, Key Encoding, Query | Identities, owned values, byte-orderable keys and shared condition semantics |
| Storage contracts and structures | Store, Generations, Radix Map, Object Table, B+ Tree, Grow List | Allocation, references, immutable snapshots, stable object IDs, maps and histories |
| Native services | Files, Catalog, Journal, Mapped | Filesystem operations, inventory, native log framing, mapped generations and publication |
| Database model | Core, Engine | Public contracts and the implementation of schema, reads, transactions, queries, history and merges |
| Assemblies | Memory, Shared | Heap-backed and native file-backed databases |
| Python | Core Py, Python, Test Py, Shared Py | Python contracts, YIDL-generated object facade, reference provider and native provider integration |
| Diagnostics and development | Log, Testing, GCI, Docs | Structured diagnostics, reusable test support, remote qualification and this site |

Dependency arrows in the workspace map mean “uses directly.” Generic storage
structures know no model. Engine's production dependency closure does not reach
Files, Catalog, Journal or Mapped. Shared supplies those services through the
provider interfaces.

## The Python application interface

Most application code should use the generated object model. YIDL-backed class
generation supplies classes from committed concept metadata; the object facade
provides typed attributes, collections, queries and transactions over a compatible
Core Py provider:

```text
YIDL-generated Python classes and gyldan.ObjectHandle
    -> Core Py provider interface
    -> compatible provider
```

The reference provider supplies this interface for object-layer validation.
Shared Py is being connected to it so generated-class application code can use
native file-backed storage. That native adapter's completion and qualification
must be read from the exact bundled source/evidence; this integration is active
work, not a permanent split between the application model and Shared.

## The existing low-level native route

The native scripting/CLI checkpoint already supplies this route:

```text
gyldan-shared CLI or gyldan_shared.NativeHandle
    -> CPython bridge
    -> Shared storage/session assembly
    -> Engine model operations
    -> persistent structures and native services
```

This dictionary-oriented scripting handle is a smaller interface. It supports
concepts, records, explicit transactions, folder references and historical reads.
Its recorded checkpoint does not establish complete Core Py provider conformance.
Use the explicitly compatible adapter for `ObjectHandle` and folder helpers;
do not silently substitute a memory provider for a requested native database.
Low-level examples remain useful for diagnostics, CLI behavior and binding work,
while the generated-class model is the primary application interface.

## Logical identity and storage identity

A logical database UUID, a handle UUID and an instance UUID identify different
things. An object-table ID is a storage indirection used inside an allocation
domain. A segment address locates an allocation. A native file identity names a
file with validated metadata. These domains are kept distinct.

The same instance UUID can resolve to different immutable allocations in two
transaction views. A raw address is therefore insufficient to describe a model
version. The transaction retains the relevant roots and ancestry coordinates.

## Memory and Shared

Memory supplies heap segments, unit ownership and process/UUID services. It can
capture logical records and replay them, but does not provide file durability.
Its default journal collaborator does not retain a native transaction log.

Shared supplies native journal adapters, writer authority, mapped storage,
inventory, recovery and working-set activation. Its model semantics remain
Engine semantics. This allows model conformance to be exercised in Memory before
native recovery and filesystem behavior are qualified separately.

Continue with [the request lifecycle](request-lifecycle.md),
[publication and journals](publication-and-journals.md), and the
[current qualification boundaries](../releases/status.md).
