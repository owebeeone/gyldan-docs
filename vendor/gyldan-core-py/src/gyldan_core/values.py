"""Immutable model values. Storage identity differs from numeric query equality."""

import math
import struct
from dataclasses import dataclass
from enum import Enum
from typing import Any
from uuid import UUID

from .errors import NotAcceptable


class HandleEnum(Enum):
    COW = "cow"
    OVERLAY = "overlay"


def _validate_tree_layout(bplus_node_size: int, radix_node_size: int) -> None:
    if any(type(size) is not int or not 2 <= size <= 2**63 - 3
           for size in (bplus_node_size, radix_node_size)):
        raise NotAcceptable("invalid_tree_layout")


class PropertyType(Enum):
    STRING = "string"
    NUMBER = "number"
    BIGINT = "bigint"
    BOOLEAN = "boolean"
    NULL = "null"
    CONCEPT_INSTANCE = "concept_instance"
    UNKNOWN = "unknown"


class AllKeysEnum(Enum):
    ALL = "all"


class TransactionStatus(Enum):
    COMMITTED = "committed"
    NOT_COMMITTED = "not_committed"
    UNKNOWN = "unknown"


Key = int | str | bool | float | None


def _text(value: str, *, nonempty: bool = False) -> str:
    if type(value) is not str or (nonempty and not value):
        raise NotAcceptable("invalid_text")
    try:
        value.encode("utf-8")
    except UnicodeEncodeError as error:
        raise NotAcceptable("invalid_text") from error
    return value


def _uuid(value: str) -> str:
    if type(value) is not str:
        raise NotAcceptable("invalid_uuid")
    try:
        result = str(UUID(value))
    except ValueError as error:
        raise NotAcceptable("invalid_uuid") from error
    if result != value:
        raise NotAcceptable("invalid_uuid")
    return result


def _key(value: Key) -> tuple:
    """Canonical tagged key, also suitable for CORE-54 ordering."""
    if isinstance(value, QueryKey):
        value = value.value
    if value is None:
        return (0,)
    if type(value) is bool:
        return (1, value)
    if type(value) is int:
        return (2, value)
    if type(value) is float and not math.isnan(value):
        return (3, 0.0 if value == 0 else value)
    if type(value) is str:
        return (4, _text(value))
    raise NotAcceptable("invalid_key")


@dataclass(frozen=True, eq=False)
class QueryKey:
    """Owning tagged Query key. Python-equal numeric kinds remain distinct.

    Use these keys when constructing a dict containing both 1 and 1.0, for
    example. A raw Python dict has already lost that distinction before any
    database call can inspect it. None is the single-value selector.
    """

    value: Key

    def __post_init__(self):
        if isinstance(self.value, QueryKey):
            object.__setattr__(self, "value", self.value.value)
        tag = _key(self.value)
        if tag[0] == 3 and tag[1] == 0:
            object.__setattr__(self, "value", 0.0)

    @property
    def kind(self):
        return ("none", "boolean", "integer", "float", "text")[_key(self.value)[0]]

    def __eq__(self, other):
        return isinstance(other, QueryKey) and _key(self.value) == _key(other.value)

    def __hash__(self):
        return hash(_key(self.value))

    def __lt__(self, other):
        if not isinstance(other, QueryKey):
            return NotImplemented
        return _key(self.value) < _key(other.value)


# Public input type includes the owning tagged wrapper as well as raw forms.
Key = int | str | bool | float | None | QueryKey


@dataclass(frozen=True)
class HandleId:
    id: str


@dataclass(frozen=True, eq=False)
class PropertyKey:
    record_id: str
    property_name: str
    property_instance_id: Key

    def __post_init__(self):
        _uuid(self.record_id)
        _text(self.property_name)
        if isinstance(self.property_instance_id, QueryKey):
            object.__setattr__(
                self, "property_instance_id", self.property_instance_id.value
            )
        tag = _key(self.property_instance_id)
        if tag[0] == 3 and tag[1] == 0:
            object.__setattr__(self, "property_instance_id", 0.0)

    def _identity(self):
        return self.record_id, self.property_name, _key(self.property_instance_id)

    def __eq__(self, other):
        return isinstance(other, PropertyKey) and self._identity() == other._identity()

    def __hash__(self):
        return hash(self._identity())


@dataclass(frozen=True, eq=False)
class PropertyValue:
    value: Any
    property_type: PropertyType

    def __post_init__(self):
        value, kind = self.value, self.property_type
        valid = (
            (kind is PropertyType.STRING and type(value) is str)
            or (
                kind is PropertyType.NUMBER
                and (
                    type(value) is float
                    or (type(value) is int and -(1 << 63) <= value < (1 << 63))
                )
            )
            or (kind is PropertyType.BIGINT and type(value) is int)
            or (kind is PropertyType.BOOLEAN and type(value) is bool)
            or (kind is PropertyType.NULL and value is None)
            or (
                kind is PropertyType.CONCEPT_INSTANCE
                and (value is None or type(value) is str)
            )
        )
        if not valid:
            raise NotAcceptable("invalid_value")
        if kind is PropertyType.STRING:
            _text(value)
        if kind is PropertyType.CONCEPT_INSTANCE and value is not None:
            _uuid(value)

    def _identity(self):
        payload = (
            struct.pack(">d", self.value) if type(self.value) is float else self.value
        )
        return self.property_type, type(self.value), payload

    def __eq__(self, other):
        return (
            isinstance(other, PropertyValue) and self._identity() == other._identity()
        )

    def __hash__(self):
        return hash(self._identity())


@dataclass(frozen=True)
class LayerChange:
    handle_uuid: str
    change_number: int

    def __post_init__(self):
        _uuid(self.handle_uuid)
        if type(self.change_number) is not int or self.change_number < 0:
            raise NotAcceptable("invalid_change")


@dataclass(frozen=True)
class Version:
    layers: tuple[LayerChange, ...]

    def __post_init__(self):
        if (
            type(self.layers) is not tuple
            or not self.layers
            or any(not isinstance(x, LayerChange) for x in self.layers)
            or len({x.handle_uuid for x in self.layers}) != len(self.layers)
        ):
            raise NotAcceptable("invalid_version")


@dataclass(frozen=True)
class TransactionOutcome:
    status: TransactionStatus
    change_number: int | None = None

    def __post_init__(self):
        if not isinstance(self.status, TransactionStatus) or (
            self.change_number is not None
            and (
                self.status is not TransactionStatus.COMMITTED
                or type(self.change_number) is not int
                or self.change_number < 0
            )
        ):
            raise NotAcceptable("invalid_outcome")


ROOT_CONCEPT_ID = "92bf4a45-2d96-5038-868e-e92ccefc6052"
ROOT_CONCEPT_NAME = "concept"
ROOT_PROPERTY_CONCEPT_ID = "0a99b202-ba30-5448-937c-34fd2983fb63"
ROOT_PROPERTY_NAME = "property"
