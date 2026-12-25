"""Provider-independent migration contracts and canonical evidence encoding."""

import json
import struct
from collections.abc import Iterable, Mapping
from contextlib import contextmanager
from contextvars import ContextVar
from dataclasses import dataclass, field
from enum import StrEnum
from hashlib import sha256
from threading import local
from typing import Protocol

from .errors import NotAcceptable, NotAllowed
from .interfaces import ConceptDescriptor, PropertyDescriptor, QueryView
from .version import Version
from .values import (
    Key,
    PropertyKey,
    PropertyType,
    PropertyValue,
    QueryKey,
    _uuid,
)


class TransactionOrigin(StrEnum):
    EXPLICIT_USER = "explicit_user"
    MIGRATION_READ = "migration_read"


class MigrationMode(StrEnum):
    LIVE = "live"
    ASSESSMENT = "assessment"
    HISTORICAL = "historical"


class ValidatorRetention(StrEnum):
    """Validation policy for stored values. RETAIN_EXISTING is a deprecated opt-in."""

    RETAIN_EXISTING = "retain_existing"
    REQUIRE_REPAIR = "require_repair"


class MigrationOutcome(StrEnum):
    PASSES_UNCHANGED = "passes_unchanged"
    PASSES_AFTER_CONVERSION = "passes_after_conversion"
    REPAIR_REQUIRED = "repair_required"
    CONVERSION_FAILED = "conversion_failed"
    UNREADABLE = "unreadable"


@dataclass(frozen=True)
class TransactionInfo:
    attempt: str
    origin: TransactionOrigin
    base: Version
    logical_revision: int
    rollback_only: bool

    def __post_init__(self):
        if type(self.logical_revision) is not int or self.logical_revision < 0:
            raise NotAcceptable("invalid_revision")


@dataclass(frozen=True)
class MigrationSchemaSnapshot:
    id: str
    subject_concept: str
    anchor: Version
    graph: tuple[ConceptDescriptor, ...]
    digest: bytes


@dataclass(frozen=True)
class PythonMigrationScript:
    source: str
    class_name: str
    runtime_manifest: str
    source_digest: bytes


@dataclass(frozen=True)
class MigrationProposal:
    subject_concept: str
    name: str
    target_graph: tuple[ConceptDescriptor, ...]
    script: PythonMigrationScript | None = None
    depends_on: tuple[str, ...] = ()
    input_definitions: tuple[str, ...] = ()
    output_definitions: tuple[str, ...] = ()
    validator_policy: ValidatorRetention = ValidatorRetention.REQUIRE_REPAIR


@dataclass(frozen=True)
class MigrationReadEvidence:
    handle: str
    version: Version
    record: str
    definition: str | None
    property: str
    key: QueryKey
    kind: str
    step: str
    side: str
    digest: bytes
    _private_ordered_keys: frozenset = field(default=frozenset(), repr=False, compare=False)
    _detached_ordered_binding: bool = field(default=False, repr=False, compare=False)


@dataclass(frozen=True)
class MigrationSlotPatch:
    definition: str
    slot: PropertyKey
    value: PropertyValue | None
    output_owner: str


@dataclass(frozen=True)
class MigrationRecordPatch:
    record: str
    actual_concept: str
    target_schema: str
    slots: tuple[MigrationSlotPatch, ...]
    reads: tuple[MigrationReadEvidence, ...]
    retained: tuple[MigrationReadEvidence, ...]


@dataclass(frozen=True)
class MigrationInvocation:
    migration: str
    database_uuid: str
    handle: str
    record: str
    actual_concept: str
    source_capture: QueryView
    source_schema: MigrationSchemaSnapshot
    target_schema: MigrationSchemaSnapshot
    script: PythonMigrationScript
    mode: MigrationMode
    transaction: str | None


@dataclass(frozen=True)
class MigrationReportRow:
    database_uuid: str
    handle: str
    handle_label: str
    version: Version
    record: str | None
    actual_concept: str | None
    definition: str | None
    property: str
    key: QueryKey | None
    migration: str | None
    step: str | None
    outcome: MigrationOutcome
    reason: str
    blocks_publication: bool


MigrationCounts = tuple[tuple[MigrationOutcome, int], ...]
MigrationVersions = tuple[tuple[str, Version], ...]


@dataclass(frozen=True)
class PreparedMigration:
    """Provider-issued proposal. Providers retain opaque authority and read pins."""

    proposal: MigrationProposal
    proposal_digest: bytes
    topology_digest: bytes
    versions: MigrationVersions


@dataclass(frozen=True)
class MigrationAssessment:
    """Provider-issued summary. Only an eligible assessment can authorize staging."""

    proposal_digest: bytes
    topology_digest: bytes
    runtime_digest: bytes | None
    read_set_digest: bytes
    versions: MigrationVersions
    complete: bool
    eligible: bool
    counts: MigrationCounts
    blocking_count: int


class MigrationOld(Protocol):
    @property
    def uuid(self) -> str: ...
    @property
    def concept_uuid(self) -> str: ...
    @property
    def schema(self) -> MigrationSchemaSnapshot: ...
    def get(self, property: str, key: Key = None) -> PropertyValue | None: ...
    def keys(self, property: str) -> tuple[QueryKey, ...]: ...
    def ordered_map_keys(self, property: str) -> tuple[QueryKey, ...]: ...
    def reference(self, target_uuid: str) -> "MigrationOld": ...


class MigrationNew(MigrationOld, Protocol):
    def set(self, property: str, value: PropertyValue, key: Key = None) -> None: ...
    def remove(self, property: str, key: Key = None) -> None: ...
    def set_map_replacement_member(self, property: str, value: PropertyValue, key: Key) -> None: ...


class MigrationRunner(Protocol):
    def runtime_manifest(self) -> str: ...
    def invoke(
        self,
        invocation: MigrationInvocation,
        old_record: MigrationOld,
        new_record: MigrationNew,
    ) -> None: ...


@dataclass
class _Callback:
    active: bool = True


_callback = ContextVar[_Callback | None]("gyldan_migration_callback", default=None)
_callback_thread = local()


def in_migration_callback() -> bool:
    scope = getattr(_callback_thread, "scope", None) or _callback.get()
    return scope is not None and scope.active


@contextmanager
def migration_callback():
    """Guard synchronous Python callback reentry, including across endpoints."""
    if in_migration_callback():
        yield
        return
    scope = _Callback()
    token = _callback.set(scope)
    _callback_thread.scope = scope
    try:
        yield
    finally:
        scope.active = False
        del _callback_thread.scope
        _callback.reset(token)


def reject_migration_reentry() -> None:
    if in_migration_callback():
        raise NotAllowed("migration_transaction_control")


def _validate_json(value) -> None:
    if value is None or type(value) is bool or isinstance(value, str):
        return
    if isinstance(value, (list, tuple)):
        for item in value:
            _validate_json(item)
        return
    if isinstance(value, dict) and all(isinstance(key, str) for key in value):
        for item in value.values():
            _validate_json(item)
        return
    raise NotAcceptable("invalid_migration", "Invalid canonical JSON value")


def canonical_json(value) -> bytes:
    _validate_json(value)
    try:
        return json.dumps(
            value, ensure_ascii=False, separators=(",", ":"), sort_keys=True
        ).encode("utf-8")
    except UnicodeEncodeError as error:
        raise NotAcceptable("invalid_migration", "Invalid metadata UTF-8") from error


def canonical_digest(value) -> bytes:
    return sha256(canonical_json(value)).digest()


def parse_canonical_json(data: str | bytes):
    try:
        encoded = data.encode("utf-8") if isinstance(data, str) else data
        value = json.loads(
            encoded, object_pairs_hook=lambda pairs: dict(_unique(pairs))
        )
    except (ValueError, UnicodeError) as error:
        raise NotAcceptable("invalid_migration", "Invalid metadata JSON") from error
    if canonical_json(value) != encoded:
        raise NotAcceptable("invalid_migration", "Noncanonical metadata JSON")
    return value


def _unique(pairs):
    seen = set()
    for key, value in pairs:
        if key in seen:
            raise NotAcceptable("invalid_migration", "Duplicate metadata key")
        seen.add(key)
        yield key, value


def _decimal(value: int) -> str:
    # Convert arbitrary-size Gyldan bigints without changing interpreter limits.
    if value.bit_length() < 2048:
        return str(value)
    sign = "-" if value < 0 else ""
    value = abs(value)
    chunks = []
    while value >= 10**18:
        value, chunk = divmod(value, 10**18)
        chunks.append(f"{chunk:018d}")
    return sign + str(value) + "".join(reversed(chunks))


def _hex(digest: bytes) -> str:
    if type(digest) is not bytes or len(digest) != 32:
        raise NotAcceptable("invalid_migration", "Expected a SHA-256 digest")
    return digest.hex()


def _binary64(value: float) -> str:
    return struct.pack(">d", value).hex()


def _optional_uuid(value: str | None) -> str | None:
    return None if value is None else _uuid(value)


def encode_version(version: Version) -> str:
    return version.to_text()


def encode_key(key: Key) -> list:
    key = QueryKey(key)
    kind, value = key.kind, key.value
    if kind == "none":
        return [kind]
    if kind == "integer":
        value = _decimal(value)
    elif kind == "float":
        value = _binary64(value)
    return [kind, value]


def encode_value(value: PropertyValue | None) -> list | None:
    if value is None:
        return None
    kind, payload = value.property_type.storage_type, value.value
    if kind is PropertyType.NUMBER:
        if type(payload) is int:
            return ["integer", _decimal(payload)]
        return ["real", _binary64(payload)]
    if kind is PropertyType.BIGINT:
        return ["bigint", _decimal(payload)]
    if kind is PropertyType.BYTES:
        return ["bytes", payload.hex()]
    if kind is PropertyType.NULL:
        return ["null"]
    return [
        {
            PropertyType.STRING: "text",
            PropertyType.BOOLEAN: "boolean",
            PropertyType.CONCEPT_INSTANCE: "reference",
        }[kind],
        payload,
    ]


def encode_definition(definition: PropertyDescriptor) -> dict:
    metadata = dict(_unique(definition.metadata))

    def optional(name, kind):
        value = metadata.get(name)
        if value is None:
            return None
        if value.property_type is not kind:
            raise NotAcceptable(
                "invalid_migration", f"Invalid definition metadata {name}"
            )
        return value.value

    return {
        "definition": _uuid(definition.identity),
        "name": definition.name,
        "type": definition.property_type.value,
        "required": definition.required,
        "default_value": encode_value(definition.default),
        "target_concept": optional("target_concept", PropertyType.CONCEPT_INSTANCE),
        **{
            field: optional(field, PropertyType.STRING)
            for field in (
                "python_name",
                "shape",
                "element_type",
                "value_type",
                "validator",
            )
        },
    }


def encode_graph(
    graph: Iterable[ConceptDescriptor] | Mapping[str, ConceptDescriptor],
) -> list:
    descriptors = graph.values() if isinstance(graph, Mapping) else graph
    return [
        {
            "concept_id": identity,
            "name": descriptor.name,
            "python_name": descriptor.python_name,
            "extends": [_uuid(parent) for parent in descriptor.parents],
            "properties": [
                encode_definition(prop)
                for _, prop in sorted(
                    _unique(
                        ((prop.name, prop.identity), prop)
                        for prop in descriptor.properties
                    )
                )
            ],
        }
        for identity, descriptor in sorted(
            _unique(
                (_uuid(descriptor.identity), descriptor) for descriptor in descriptors
            )
        )
    ]


def encode_topology(rows: Iterable[tuple[str, bool, Version]]) -> list:
    pins = []
    for handle, (closed, version) in sorted(_unique(
        (_uuid(handle), (closed, version)) for handle, closed, version in rows
    )):
        if (type(closed) is not bool or not isinstance(version, Version)
                or version.layers[0].handle_uuid != handle):
            raise NotAcceptable("invalid_migration", "Invalid topology pin")
        pins.append({"closed": closed, "handle": handle, "version": version.to_text()})
    return ["gyldan.migration.topology.v2", pins]


def _ids(values: Iterable[str]) -> list[str]:
    return sorted(
        identity for identity, _ in _unique((_uuid(item), None) for item in values)
    )


def encode_proposal(proposal: MigrationProposal) -> dict:
    script = proposal.script
    return {
        "subject_concept": _uuid(proposal.subject_concept),
        "name": proposal.name,
        "target_graph": encode_graph(proposal.target_graph),
        "script": None
        if script is None
        else {
            "source": script.source,
            "class_name": script.class_name,
            "runtime_manifest": script.runtime_manifest,
            "source_digest": _hex(script.source_digest),
        },
        "depends_on": _ids(proposal.depends_on),
        "input_definitions": _ids(proposal.input_definitions),
        "output_definitions": _ids(proposal.output_definitions),
        "validator_policy": proposal.validator_policy.value,
    }


def proposal_digest(proposal: MigrationProposal) -> bytes:
    return canonical_digest(encode_proposal(proposal))


def read_digest(kind: str, payload) -> bytes:
    domain = "gyldan.migration.ordered_keys.v1" if kind == "ordered_keys" else "gyldan.migration.read.v1"
    return canonical_digest([domain, kind, payload])


def encode_read(row: MigrationReadEvidence) -> dict:
    return {
        "handle": _uuid(row.handle),
        "version": encode_version(row.version),
        "record": _uuid(row.record),
        "definition": _optional_uuid(row.definition),
        "property": row.property,
        "key": encode_key(row.key),
        "kind": row.kind,
        "step": _uuid(row.step),
        "side": row.side,
        "digest": _hex(row.digest),
    }


def read_set_digest(rows: Iterable[MigrationReadEvidence]) -> bytes:
    encoded = sorted({canonical_json(encode_read(row)) for row in rows})
    return sha256(
        b'["gyldan.migration.read_set.v2",[' + b",".join(encoded) + b"]]"
    ).digest()


def _count(value: int) -> str:
    if type(value) is not int or not 0 <= value < 1 << 64:
        raise NotAcceptable("invalid_migration", "Invalid migration row count")
    return _decimal(value)


def _counts(counts: MigrationCounts) -> list[str]:
    if tuple(outcome for outcome, _ in counts) != tuple(MigrationOutcome):
        raise NotAcceptable("invalid_migration", "Expected counts in outcome order")
    return [_count(count) for _, count in counts]


def scan_digest(
    handle: str,
    version: Version,
    source_graph_digest: bytes,
    target_graph_digest: bytes,
    read_set_digest: bytes,
    counts: MigrationCounts,
    blocking_count: int,
) -> bytes:
    return canonical_digest(
        [
            "gyldan.migration.scan.v2",
            _uuid(handle),
            encode_version(version),
            _hex(source_graph_digest),
            _hex(target_graph_digest),
            _hex(read_set_digest),
            _counts(counts),
            _count(blocking_count),
        ]
    )


def assessment_digest(
    proposal_digest: bytes,
    topology_digest: bytes,
    runtime_digest: bytes | None,
    read_set_digest: bytes,
    scans: Iterable[tuple[str, bytes]],
    counts: MigrationCounts,
    blocking_count: int,
    complete: bool,
    eligible: bool,
) -> bytes:
    return canonical_digest(
        [
            "gyldan.migration.assessment.v1",
            _hex(proposal_digest),
            _hex(topology_digest),
            None if runtime_digest is None else _hex(runtime_digest),
            _hex(read_set_digest),
            [
                [handle, _hex(digest)]
                for handle, digest in sorted(
                    _unique((_uuid(handle), digest) for handle, digest in scans)
                )
            ],
            _counts(counts),
            _count(blocking_count),
            complete,
            eligible,
        ]
    )
