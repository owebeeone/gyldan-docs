"""Provider ABCs. No storage implementation or backend discovery lives here."""

from abc import ABC, abstractmethod
from collections.abc import Callable, Iterator, Mapping
from dataclasses import dataclass
from typing import TYPE_CHECKING

from .conditions import Condition
from .query import SortTerm
from .version import Version
from .values import (
    AllKeysEnum,
    HandleEnum,
    Key,
    LayerChange,
    PropertyKey,
    PropertyType,
    PropertyValue,
    QueryKey,
    TransactionOutcome,
)

if TYPE_CHECKING:
    from gyldan_validator import Rule

    from .migrations import (
        MigrationAssessment,
        MigrationProposal,
        MigrationReportRow,
        MigrationRunner,
        PreparedMigration,
        TransactionInfo,
    )


@dataclass(frozen=True)
class QueryView:
    version: Version
    transaction_uuid: str | None = None
    revision: int = 0


@dataclass(frozen=True)
class PropertyDescriptor:
    identity: str
    name: str
    property_type: PropertyType
    required: bool
    default: PropertyValue | None
    metadata: tuple[tuple[str, PropertyValue], ...] = ()


@dataclass(frozen=True)
class ConceptDescriptor:
    identity: str
    name: str
    parents: tuple[str, ...]
    properties: tuple[PropertyDescriptor, ...]
    schema_view: Version
    python_name: str | None = None


@dataclass(frozen=True)
class QueryMetadata:
    instance_id: str
    concept_id: str
    query_view: QueryView
    class_schema_view: Version
    descriptors: Mapping[str, ConceptDescriptor]
    class_available: bool
    migration_aware: bool = False


class DatabaseIdentity:
    """Opaque runtime database identity; holding it does not retain the database."""


@dataclass(frozen=True)
class PropertyReading:
    """One captured scalar/collection read, including defaults and reference classes.

    Providers may return the supplied cached reading unchanged when its token
    still names this view. This checks freshness without fetching the value
    again or making a second public metadata call on a cache miss.
    """

    database_identity: DatabaseIdentity
    instance_id: str
    property_name: str
    key: QueryKey
    value: PropertyValue | None
    definition: PropertyDescriptor
    view: QueryView
    metadata: QueryMetadata
    reference: QueryMetadata | None = None
    entries: tuple[tuple[QueryKey, PropertyValue], ...] | None = None
    references: Mapping[QueryKey, QueryMetadata] | None = None
    entry_order: str = "canonical"


class ConceptBuilder(ABC):
    @abstractmethod
    def get_concept_name(self) -> str: ...
    @abstractmethod
    def set_property(self, property_name: str, value: PropertyValue) -> None: ...
    @abstractmethod
    def set_keyed_property(
        self, property_name: str, property_instance_id: Key, value: PropertyValue
    ) -> None: ...
    @abstractmethod
    def build(self) -> str: ...


class ConceptInstance(ABC):
    @abstractmethod
    def get_property_or(self, property_name: str, default=None): ...
    @abstractmethod
    def get_own_property_definitions(self) -> dict[str, "ConceptInstance"]: ...
    @abstractmethod
    def get_property_keys(self, property_name: str) -> tuple[QueryKey, ...]: ...
    @abstractmethod
    def remove_keyed_property(self, property_name: str, key: Key) -> None: ...
    @abstractmethod
    def get_handle(self) -> "Handle": ...
    @abstractmethod
    def get_instance_id(self) -> str: ...
    @abstractmethod
    def get_concept_id(self) -> str: ...
    @abstractmethod
    def get_concept_name(self) -> str: ...
    @abstractmethod
    def get_property_definitions(self) -> dict[str, "ConceptInstance"]: ...
    @abstractmethod
    def get_property_definition(self, property_name: str) -> "ConceptInstance": ...
    @abstractmethod
    def define_property(
        self,
        name: str,
        property_type: PropertyType,
        required: bool,
        default: PropertyValue | None = None,
        *,
        validator: "Rule | None" = None,
    ) -> str: ...
    @abstractmethod
    def use_property(self, property_id: str) -> None: ...
    @abstractmethod
    def create_instance(self) -> str: ...
    @abstractmethod
    def get_concept_builder(self, concept_name: str) -> ConceptBuilder: ...
    @abstractmethod
    def get_property(self, property_name: str) -> PropertyValue: ...
    @abstractmethod
    def get_keyed_property(
        self, property_name: str, property_instance_id: Key
    ) -> PropertyValue: ...
    @abstractmethod
    def set_property(self, property_name: str, value: PropertyValue) -> None: ...
    @abstractmethod
    def set_keyed_property(
        self, property_name: str, property_instance_id: Key, value: PropertyValue
    ) -> None: ...
    @abstractmethod
    def move_map_entry_to_end(
        self, property_name: str, key: Key, value: PropertyValue
    ) -> None: ...
    @abstractmethod
    def remove_property(self, property_name: str) -> None: ...


class QueryCursor(ABC):
    @abstractmethod
    def __iter__(self) -> Iterator[ConceptInstance]: ...
    @abstractmethod
    def metadata(self, instance: ConceptInstance) -> QueryMetadata: ...


class Handle(ABC):
    @abstractmethod
    def transaction_info(self) -> "TransactionInfo | None": ...
    @abstractmethod
    def install_migrations(self) -> None: ...
    @abstractmethod
    def ensure_migrated(self, instance_id: str) -> bool: ...
    @abstractmethod
    def run_migrations(self, concept_id: str) -> int: ...
    @abstractmethod
    def set_migration_runner(self, runner: "MigrationRunner | None") -> None: ...
    @abstractmethod
    def prepare_schema_change(self, proposal: "MigrationProposal") -> "PreparedMigration": ...
    @abstractmethod
    def check_migrations(
        self, prepared: "PreparedMigration", report: "Callable[[MigrationReportRow], bool]"
    ) -> "MigrationAssessment": ...
    @abstractmethod
    def stage_schema_change(
        self,
        expected_attempt: str,
        prepared: "PreparedMigration",
        assessment: "MigrationAssessment",
    ) -> None: ...
    @abstractmethod
    def database_identity(self) -> DatabaseIdentity: ...
    @abstractmethod
    def in_transaction(self) -> bool: ...
    @abstractmethod
    def is_fixed(self) -> bool: ...
    @abstractmethod
    def is_closed(self) -> bool: ...
    @abstractmethod
    def concept_is_a(self, concept_id: str, ancestor_id: str) -> bool: ...
    @abstractmethod
    def snapshot(self, *, committed: bool = False) -> "Handle": ...
    @abstractmethod
    def describe_instance(self, instance_id: str) -> QueryMetadata: ...
    @abstractmethod
    def schema(self, concept_id: str) -> Mapping[str, ConceptDescriptor]: ...
    @abstractmethod
    def reading(
        self,
        instance_id: str,
        property_name: str,
        key: Key = None,
        *,
        cached: PropertyReading | None = None,
        entries: bool = False,
        entry_order: str = "canonical",
        committed: bool = False,
    ) -> PropertyReading: ...
    @abstractmethod
    def get_id(self) -> str: ...
    @abstractmethod
    def get_version(self) -> Version: ...
    @abstractmethod
    def close(self) -> None: ...
    @abstractmethod
    def get_instance(self, instance_id: str) -> ConceptInstance: ...
    @abstractmethod
    def get_concept(self, concept_name: str) -> ConceptInstance: ...
    @abstractmethod
    def get_concept_instance(
        self, concept_name: str, instance_id: str, *, include_derived: bool = False
    ) -> ConceptInstance: ...
    @abstractmethod
    def instances_of(self, concept_id: str) -> QueryCursor: ...
    @abstractmethod
    def find(
        self, concept_id: str, condition: Condition, *, order: tuple[SortTerm, ...] = ()
    ) -> QueryCursor: ...
    @abstractmethod
    def get_store_property(self, property_name: str) -> PropertyValue: ...
    @abstractmethod
    def set_store_property(self, property_name: str, value: PropertyValue) -> None: ...
    @abstractmethod
    def set_keyed_store_property(
        self, property_name: str, key: Key, value: PropertyValue
    ) -> None: ...
    @abstractmethod
    def get_keyed_property(
        self, property_name: str, property_instance_id: Key
    ) -> PropertyValue: ...
    @abstractmethod
    def start_transaction(self) -> "Handle": ...
    @abstractmethod
    def commit(self) -> int: ...
    @abstractmethod
    def rollback(self) -> None: ...
    @abstractmethod
    def at(self, version: Version | int) -> "Handle": ...
    @abstractmethod
    def ancestor(self, id: str | None = None, *, path: tuple[str, ...] | None = None) -> "Handle": ...
    def branches(self):
        return self.get_version().branches()
    @abstractmethod
    def record_at(
        self, instance_id: str, version: Version | int
    ) -> ConceptInstance: ...
    @abstractmethod
    def previous(
        self, instance_id: str, *, layer_uuid: str | None = None, path: tuple[str, ...] | None = None
    ) -> ConceptInstance | None: ...
    @abstractmethod
    def last_change_number(
        self, instance_id: str, *, layer_uuid: str | None = None, path: tuple[str, ...] | None = None
    ) -> LayerChange: ...
    @abstractmethod
    def history(
        self, instance_id: str, *, layer_uuid: str | None = None, path: tuple[str, ...] | None = None
    ) -> tuple[LayerChange, ...]: ...
    @abstractmethod
    def changed_properties(self, change: LayerChange) -> tuple[PropertyKey, ...]: ...
    @abstractmethod
    def created_instances(self, change: LayerChange) -> tuple[str, ...]:
        """Instances created by one change, sorted, including any with no slot set."""
    @abstractmethod
    def last_property_change(
        self, property: PropertyKey, *, layer_uuid: str | None = None, path: tuple[str, ...] | None = None
    ) -> LayerChange | None: ...
    @abstractmethod
    def get_parent_ids(self) -> tuple[str, ...]: ...
    @abstractmethod
    def iterator(self) -> Iterator["Handle"]: ...
    @abstractmethod
    def iterator_for(
        self, properties: set[PropertyKey], *, layer_uuid: str | None = None, path: tuple[str, ...] | None = None
    ) -> Iterator["Handle"]: ...
    @abstractmethod
    def create_handle(
        self, mode: HandleEnum | None = None, *, parents: tuple["Handle", ...] = (),
        links: tuple[tuple["Handle", HandleEnum], ...] | None = None,
        bplus_node_size: int = 14, radix_node_size: int = 32,
    ) -> "Handle": ...
    @abstractmethod
    def merge(self, *, parent: "Handle | None" = None) -> int: ...
    @abstractmethod
    def merge_to_parent(
        self, keys: set[PropertyKey] | AllKeysEnum, *, parent: "Handle | None" = None
    ) -> int: ...


class StorageIf(ABC):
    def logging_control(self):
        """Optional LoggingControl, or None for providers without native logging."""
        return None

    @abstractmethod
    def database_id(self) -> str: ...
    @abstractmethod
    def is_read_only(self) -> bool: ...
    @abstractmethod
    def database_identity(self) -> DatabaseIdentity: ...
    @abstractmethod
    def close(self) -> None: ...
    @abstractmethod
    def is_closed(self) -> bool: ...
    @abstractmethod
    def get_handle(self, key: str) -> Handle: ...
    @abstractmethod
    def transaction_outcome(
        self, handle_uuid: str, transaction_uuid: str
    ) -> TransactionOutcome: ...
