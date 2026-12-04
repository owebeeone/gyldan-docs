"""Shared owning Query algebra, mirroring gyldan-query; providers evaluate it."""

import math
from dataclasses import dataclass, replace
from enum import Enum

from .errors import NotAcceptable
from .values import Key, PropertyType, PropertyValue, QueryKey, _key, _text


class LookKind(Enum):
    SINGLE = "single_value"
    ENTRY = "entry"
    ANY_ENTRY = "any_entry"


class TestKind(Enum):
    EXISTS = "exists"
    EQUAL = "equals"
    IN = "one_of"
    RANGE = "in_range"
    SUBSTRING = "substring"


class ConditionKind(Enum):
    ALL = "all_of"
    ANY = "any_of"
    NOT = "negation"
    LEAF = "leaf"


@dataclass(frozen=True)
class SortTerm:
    """A keyless field, direction and missing-value placement for Handle.find."""

    property_name: str
    descending: bool = False
    missing: str = "last"

    def __post_init__(self):
        _text(self.property_name, nonempty=True)
        if (type(self.descending) is not bool or type(self.missing) is not str
                or self.missing not in ("first", "last")):
            raise NotAcceptable("invalid_query_order")


def _query_order(order):
    if type(order) is not tuple or any(not isinstance(term, SortTerm) for term in order):
        raise NotAcceptable("invalid_query_order")
    return tuple(SortTerm(term.property_name, term.descending, term.missing) for term in order)


@dataclass(frozen=True)
class Look:
    property_name: str | None = None
    kind: LookKind = LookKind.SINGLE
    key: Key = None

    def __post_init__(self):
        if self.property_name is not None:
            _text(self.property_name, nonempty=True)
        canonical_key = _key(self.key)
        if (
            not isinstance(self.kind, LookKind)
            or (self.kind is LookKind.ENTRY and canonical_key == _key(None))
            or (self.kind is not LookKind.ENTRY and self.key is not None)
        ):
            raise NotAcceptable("invalid_look")
        if self.kind is LookKind.ENTRY and not isinstance(self.key, QueryKey):
            object.__setattr__(self, "key", QueryKey(self.key))

    @classmethod
    def single_value(cls):
        return cls()

    @classmethod
    def any_entry(cls):
        return cls(kind=LookKind.ANY_ENTRY)

    @classmethod
    def entry(cls, key):
        return cls(kind=LookKind.ENTRY, key=key)


@dataclass(frozen=True)
class Bound:
    value: PropertyValue
    inclusive: bool = True

    def __post_init__(self):
        if (
            not isinstance(self.value, PropertyValue)
            or type(self.inclusive) is not bool
        ):
            raise NotAcceptable("invalid_bound")


def _family(value):
    if value.property_type in (PropertyType.NUMBER, PropertyType.BIGINT):
        return "numeric"
    return value.property_type.value


@dataclass(frozen=True)
class Test:
    kind: TestKind
    values: tuple[PropertyValue, ...] = ()
    lower: Bound | None = None
    upper: Bound | None = None

    def __post_init__(self):
        if (
            not isinstance(self.kind, TestKind)
            or type(self.values) is not tuple
            or any(not isinstance(x, PropertyValue) for x in self.values)
            or any(
                x is not None and not isinstance(x, Bound)
                for x in (self.lower, self.upper)
            )
        ):
            raise NotAcceptable("invalid_test")
        if (
            (self.kind in (TestKind.EQUAL, TestKind.SUBSTRING) and len(self.values) != 1)
            or (self.kind in (TestKind.EXISTS, TestKind.RANGE) and self.values)
            or (self.kind is not TestKind.RANGE and (self.lower or self.upper))
        ):
            raise NotAcceptable("invalid_test")
        if (
            self.kind is TestKind.SUBSTRING
            and self.values[0].property_type not in (PropertyType.STRING, PropertyType.BYTES)
        ):
            raise NotAcceptable("wrong_value_kind")
        bounds = [b.value for b in (self.lower, self.upper) if b is not None]
        if any(
            type(v.value) is float and math.isnan(v.value)
            for v in (*self.values, *bounds)
        ):
            raise NotAcceptable("no_order")
        if self.kind is TestKind.RANGE and any(
            _family(v) in ("null", "concept_instance") for v in bounds
        ):
            raise NotAcceptable("unordered_bound")
        if len(bounds) == 2 and _family(bounds[0]) != _family(bounds[1]):
            raise NotAcceptable("incompatible_bounds")

    @classmethod
    def equals(cls, value):
        return cls(TestKind.EQUAL, (value,))

    @classmethod
    def one_of(cls, values):
        return cls(TestKind.IN, tuple(values))

    @classmethod
    def substring(cls, value):
        return cls(TestKind.SUBSTRING, (value,))

    @classmethod
    def in_range(cls, lower=None, upper=None):
        return cls(TestKind.RANGE, lower=lower, upper=upper)

    @classmethod
    def exists(cls):
        return cls(TestKind.EXISTS)


@dataclass(frozen=True)
class Condition:
    kind: ConditionKind
    children: tuple["Condition", ...] = ()
    look: Look | None = None
    test: Test | None = None

    def __post_init__(self):
        if (
            not isinstance(self.kind, ConditionKind)
            or type(self.children) is not tuple
            or any(not isinstance(x, Condition) for x in self.children)
        ):
            raise NotAcceptable("invalid_condition")
        if self.kind is ConditionKind.LEAF:
            if (
                self.children
                or not isinstance(self.look, Look)
                or not isinstance(self.test, Test)
                or self.look.property_name is None
            ):
                raise NotAcceptable("invalid_condition")
        elif (
            self.look is not None
            or self.test is not None
            or (self.kind is ConditionKind.NOT and len(self.children) != 1)
        ):
            raise NotAcceptable("invalid_condition")

    @classmethod
    def leaf(cls, property_or_look, look_or_test, test=None):
        """C++ Query forms leaf(property, test) / leaf(property, look, test).

        The first-version leaf(Look(property), test) form uses the same AST.
        """
        if isinstance(property_or_look, Look):
            if test is not None:
                raise NotAcceptable("invalid_condition")
            look, predicate = property_or_look, look_or_test
        else:
            _text(property_or_look, nonempty=True)
            look = Look.single_value() if test is None else look_or_test
            if not isinstance(look, Look):
                raise NotAcceptable("invalid_look")
            predicate = look_or_test if test is None else test
            look = replace(look, property_name=property_or_look)
        return cls(ConditionKind.LEAF, look=look, test=predicate)

    @classmethod
    def all_of(cls, *children):
        return cls(ConditionKind.ALL, children)

    @classmethod
    def any_of(cls, *children):
        return cls(ConditionKind.ANY, children)

    def __and__(self, other):
        return Condition.all_of(self, other)

    def __or__(self, other):
        return Condition.any_of(self, other)

    def __invert__(self):
        return Condition(ConditionKind.NOT, (self,))

    @property
    def parts(self):
        return self.children

    @property
    def property(self):
        return "" if self.look is None else self.look.property_name

    @classmethod
    def negation(cls, part):
        return cls(ConditionKind.NOT, (part,))


__all__ = [
    "Bound",
    "Condition",
    "ConditionKind",
    "Look",
    "LookKind",
    "QueryKey",
    "Test",
    "TestKind",
]
