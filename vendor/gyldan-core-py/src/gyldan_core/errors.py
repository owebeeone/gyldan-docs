"""Backend-independent errors. Reasons are stable, machine-readable text."""


class _Reason:
    def __init__(self, reason: str, message: str | None = None):
        self.reason = reason
        super().__init__(message or reason)


class NotThere(_Reason, KeyError):
    """The requested instance, value or historical position is absent."""


class NotAcceptable(_Reason, ValueError):
    """An input or proposed model change is invalid."""


class NotAllowed(_Reason, RuntimeError):
    """An operation is invalid in the current lifecycle state."""


class WriterBusy(_Reason, RuntimeError):
    """Another transaction owns this unit's writer capability."""

    def __init__(self, reason: str, unit: str, message: str | None = None):
        self.unit = unit
        super().__init__(reason, message)


class DatabaseRefused(_Reason, RuntimeError):
    """A database cannot be opened or used as requested."""


class CommitOutcomeUnknown(_Reason, OSError):
    def __init__(self, reason: str, handle_uuid: str, transaction_uuid: str):
        self.handle_uuid = handle_uuid
        self.transaction_uuid = transaction_uuid
        super().__init__(reason)


class StagingIOError(OSError):
    """A staging append failed and its transaction is known not committed.

    The provider has restored the pinned start view. Ending the failed
    transaction reports this error again; a new transaction can use the same
    session after internal writer recovery. Commit failures never use this type.
    """

    phase = "staging"
    known_noncommit = True
    reason = "staging_io_failure"

    def __init__(self, cause: OSError, handle_uuid: str, transaction_uuid: str):
        if not isinstance(cause, OSError):
            raise TypeError("StagingIOError requires the original OSError")
        super().__init__(*cause.args)
        self.handle_uuid = handle_uuid
        self.transaction_uuid = transaction_uuid
        self.cause = cause
        self.__cause__ = cause
        self.errno, self.strerror = cause.errno, cause.strerror
        self.filename, self.filename2 = cause.filename, cause.filename2
        if hasattr(cause, "winerror"):
            self.winerror = cause.winerror


class MigrationFailed(NotAcceptable):
    """A migration could not load, copy, execute, validate or attach."""

    def __init__(
        self, migration_uuid, handle_uuid, record_uuid=None, *,
        phase, property=None, key=None, reason="migration_failed", message=None,
    ):
        self.migration_uuid = migration_uuid
        self.handle_uuid = handle_uuid
        self.record_uuid = record_uuid
        self.property = property
        self.key = key
        self.phase = phase
        super().__init__(reason, message)


class SchemaChanged(NotAllowed):
    """The operation no longer belongs to the current effective schema."""
