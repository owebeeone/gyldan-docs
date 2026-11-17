"""Folder-bound database catalogue contract and immutable inventory values.

A concrete provider binds this interface to a directory. Tests can inject a
memory catalogue with the same interface; no filesystem implementation is here.
"""

import re
from abc import ABC, abstractmethod
from dataclasses import dataclass

from .errors import DatabaseRefused, NotAcceptable
from .interfaces import StorageIf
from .values import _text, _uuid


def validate_database_name(name: str) -> str:
    """The portable DatabaseStem grammar fixed by gyldan-catalog."""
    _text(name, nonempty=True)
    if (
        len(name) > 64
        or re.fullmatch(r"[a-z0-9](?:[a-z0-9_-]*[a-z0-9])?", name) is None
        or name in {"con", "prn", "aux", "nul"}
        or re.fullmatch(r"(?:com|lpt)[1-9]", name)
    ):
        raise NotAcceptable("invalid_database_name")
    return name


@dataclass(frozen=True)
class DatabaseProblem:
    reason: str
    files: tuple[str, ...] = ()
    names: tuple[str, ...] = ()

    def __post_init__(self):
        _text(self.reason, nonempty=True)
        if type(self.files) is not tuple or type(self.names) is not tuple:
            raise NotAcceptable("invalid_database_problem")
        for identity in self.files:
            _uuid(identity)
        for name in self.names:
            _text(name, nonempty=True)


@dataclass(frozen=True)
class DatabaseInfo:
    name: str | None
    root_journal: str | None
    database_id: str
    problems: tuple[DatabaseProblem, ...] = ()

    def __post_init__(self):
        _uuid(self.database_id)
        if self.name is not None:
            validate_database_name(self.name)
        if self.root_journal is not None:
            _text(self.root_journal, nonempty=True)
            if any(c in self.root_journal for c in "/\\"):
                raise NotAcceptable("invalid_root_journal")
        if type(self.problems) is not tuple or any(
            not isinstance(p, DatabaseProblem) for p in self.problems
        ):
            raise NotAcceptable("invalid_database_problem")


def select_database(inventory, database_id=None, *, name=None, root_journal=None):
    """Select only from a complete inventory; never guess a selector's kind."""
    if sum(x is not None for x in (database_id, name, root_journal)) > 1:
        raise DatabaseRefused("conflicting_selectors")
    if database_id is not None:
        _uuid(database_id)
    if name is not None:
        validate_database_name(name)
    if root_journal is not None:
        _text(root_journal, nonempty=True)
        if any(c in root_journal for c in "/\\"):
            raise NotAcceptable("invalid_root_journal")
    entries = tuple(inventory)
    if any(not isinstance(item, DatabaseInfo) for item in entries):
        raise NotAcceptable("invalid_inventory")
    matches = tuple(
        item
        for item in entries
        if (
            (database_id is None or item.database_id == database_id)
            and (name is None or item.name == name)
            and (root_journal is None or item.root_journal == root_journal)
        )
    )
    if not matches:
        raise DatabaseRefused("no_database" if not entries else "database_not_found")
    if len({item.database_id for item in matches}) != 1:
        raise DatabaseRefused("multiple_databases")
    chosen = matches[0]
    if sum(item.database_id == chosen.database_id for item in entries) != 1:
        raise DatabaseRefused("duplicate_root_journal")
    if chosen.problems:
        raise DatabaseRefused(chosen.problems[0].reason)
    return chosen


class DatabaseCatalog(ABC):
    """One provider-bound folder. Every open inventories the whole folder.

    A provider supplies its location at construction; applications receive this
    interface rather than importing a particular storage implementation.
    """

    @abstractmethod
    def create(self, name: str, *, database_id: str | None = None) -> StorageIf: ...

    @abstractmethod
    def databases(self) -> list[DatabaseInfo]: ...

    @abstractmethod
    def open(
        self,
        database_id: str | None = None,
        *,
        name: str | None = None,
        root_journal: str | None = None,
        read_only: bool = False,
    ) -> StorageIf: ...
