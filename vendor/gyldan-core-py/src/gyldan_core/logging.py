"""Optional provider capability for native diagnostic logging; no output code."""

from abc import ABC, abstractmethod
from os import PathLike


class LoggingControl(ABC):
    """Own logging state, not the database/model owner or Python callbacks.

    Implementations start/join native workers and release the GIL while waiting.
    disable_logging and shutdown are idempotent. shutdown is terminal; it must
    also work after the database is closed. No worker may call Python.
    """

    @abstractmethod
    def enable_logging(self, level: str) -> str: ...

    @abstractmethod
    def enable_logging_in(self, directory: str | PathLike[str], level: str) -> str: ...

    @abstractmethod
    def set_log_level(self, level: str, category: str | None = None) -> None: ...

    @abstractmethod
    def disable_logging(self) -> None: ...

    @abstractmethod
    def shutdown(self) -> None: ...
