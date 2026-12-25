"""Change handles: wake a consumer when a handle's committed view advances.

This is the provider-neutral, timer-based first stage of the change handle in
dev-docs/CHANGE_NOTIFICATIONS_PROPOSAL.md (workspace root). A `ChangeMonitor`
polls one version source on its own thread and wakes every open
`ChangeHandle` on it. Each handle keeps its own delivered position, so handles
never consume each other's changes. Providers can call `wake()` or supply
a native wakeup event. The periodic check stays as the guarantee.

Delivery is coalescing: a read returns the newest committed version that
differs from what that handle last delivered.
"""

import asyncio
import threading
import time
from dataclasses import dataclass

from .errors import NotAcceptable, NotThere

__all__ = ["Change", "ChangeHandle", "ChangeMonitor"]


@dataclass(frozen=True)
class Change:
    database_id: str
    handle_uuid: str
    version: object
    initial: bool = False


class ChangeMonitor:
    """Polls `read_version()` every `interval` seconds while handles are open.

    `read_version` must return the newest committed version of the watched
    handle. Initial and explicit checks may run on the caller's thread.
    A provider can supply a factory for a fresh event with wait(timeout),
    set() and clear() to accept external signals on the same worker.
    """

    def __init__(self, read_version, interval=1.0, on_close=None, *, wakeup_factory=threading.Event):
        if not interval > 0:
            raise NotAcceptable("invalid_interval")
        self._read_version = read_version
        self._interval = interval
        self._on_close = on_close
        self._lock = threading.Lock()
        self._check_lock = threading.Lock()
        self._wakeup_factory = wakeup_factory
        self._wakeup = wakeup_factory()
        self._handles = set()
        self._latest = read_version()
        self._error = None
        self._thread = None

    @property
    def latest(self):
        with self._lock:
            if self._error is not None:
                raise self._error
            return self._latest

    def wake(self):
        """Ask for an immediate check, for example after a filesystem event."""
        with self._lock:
            if self._wakeup is not None:
                self._wakeup.set()

    def check(self):
        """Read the current version and notify handles of a change or recovery."""
        self._observe()

    def _observe(self, wakeup=None):
        with self._check_lock:
            if wakeup is not None:
                with self._lock:
                    if wakeup is not self._wakeup:
                        return False
            try:
                version = self._read_version()
            except Exception as error:  # surfaced to every reader
                with self._lock:
                    self._error = error
                    handles = tuple(self._handles)
            else:
                with self._lock:
                    changed = self._error is not None or version != self._latest
                    self._latest = version
                    self._error = None
                    handles = tuple(self._handles) if changed else ()
        for handle in handles:
            handle._notify()
        return True

    def _run(self, wakeup):
        while True:
            wakeup.wait(self._interval)
            wakeup.clear()
            if not self._observe(wakeup):
                return

    def _attach(self, handle):
        self.check()
        with self._lock:
            if self._error is not None:
                raise self._error
            self._handles.add(handle)
            if self._thread is None:
                try:
                    if self._wakeup is None:
                        # A reattachment can race the previous worker's last
                        # close. Reconcile once after rearming the new event.
                        self._wakeup = self._wakeup_factory()
                        self._wakeup.set()
                    self._thread = threading.Thread(
                        target=self._run, args=(self._wakeup,),
                        name="gyldan-change-monitor", daemon=True,
                    )
                    self._thread.start()
                except BaseException:
                    self._handles.remove(handle)
                    self._thread = None
                    if self._wakeup is not None:
                        self._wakeup.set()
                        self._wakeup = None
                    raise
            return self._latest

    def _has_handles(self):
        with self._lock:
            return bool(self._handles)

    def _detach(self, handle):
        with self._lock:
            self._handles.remove(handle)
            if self._handles:
                return
            thread, self._thread = self._thread, None
            self._wakeup.set()
            self._wakeup = None
        if thread is not threading.current_thread():
            thread.join()
        if self._on_close is not None:
            self._on_close()


class ChangeHandle:
    """One consumer's view of a monitor. Read it, then close it.

    `read()` (async) and `read_sync()` return the newest version that differs
    from this handle's last delivered one, or None when `timeout` passes.
    A version read error is raised until the monitor observes a version again.
    Cancelling a pending `read()` abandons only that read; the position does
    not move. One read may be pending at a time. `close()` ends the handle;
    a pending read then raises NotThere("change_handle_closed").
    """

    def __init__(self, monitor, database_id, handle_uuid, *, include_initial=False,
                 open_reader=None):
        self._monitor = monitor
        self.database_id = database_id
        self.handle_uuid = handle_uuid
        self._open_reader = open_reader
        self._condition = threading.Condition()
        self._initial_pending = include_initial
        self._pending = False
        self._future = None
        self._closed = False
        baseline = monitor._attach(self)
        self._position = None if include_initial else baseline

    # State shared by the sync and async paths.

    def _take(self):
        """Return the next Change if one is ready, holding the condition."""
        if self._closed:
            raise NotThere("change_handle_closed")
        latest = self._monitor.latest
        if self._position is None or latest != self._position:
            change = Change(self.database_id, self.handle_uuid, latest, self._initial_pending)
            self._position = latest
            self._initial_pending = False
            return change
        return None

    def _notify(self):
        with self._condition:
            self._condition.notify_all()
            future = self._future
        if future is not None:
            loop = future.get_loop()
            loop.call_soon_threadsafe(self._settle, future)

    def _settle(self, future):
        if future.done():
            return
        with self._condition:
            if self._future is not future:
                return
            try:
                change = self._take()
            except Exception as error:
                self._future = None
                future.set_exception(error)
                return
            if change is not None:
                self._future = None
                future.set_result(change)

    def _begin(self):
        if self._pending:
            raise NotAcceptable("change_handle_busy")
        self._pending = True

    # Public API.

    @property
    def closed(self):
        return self._closed

    def poll(self):
        with self._condition:
            self._begin()
            try:
                return self._take()
            finally:
                self._pending = False

    def read_sync(self, timeout=None):
        deadline = None if timeout is None else time.monotonic() + timeout
        with self._condition:
            self._begin()
            try:
                while True:
                    change = self._take()
                    if change is not None:
                        return change
                    remaining = None if deadline is None else deadline - time.monotonic()
                    if remaining is not None and remaining <= 0:
                        return None
                    self._condition.wait(remaining)
            finally:
                self._pending = False

    async def read(self, timeout=None):
        loop = asyncio.get_running_loop()
        with self._condition:
            self._begin()
            try:
                change = self._take()
            except BaseException:
                self._pending = False
                raise
            if change is not None:
                self._pending = False
                return change
            future = loop.create_future()
            self._future = future
        try:
            if timeout is None:
                return await future
            return await asyncio.wait_for(asyncio.shield(future), timeout)
        except TimeoutError:
            return None
        finally:
            with self._condition:
                if self._future is future:
                    self._future = None
                self._pending = False
            if not future.done():
                future.cancel()

    def open_reader(self):
        if self._open_reader is None:
            raise NotAcceptable("no_reader")
        return self._open_reader()

    def close(self):
        with self._condition:
            if self._closed:
                return
            self._closed = True
            self._condition.notify_all()
            future = self._future
        if future is not None:
            future.get_loop().call_soon_threadsafe(self._settle, future)
        self._monitor._detach(self)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    async def __aenter__(self):
        return self

    async def __aexit__(self, *exc):
        self.close()

    def __iter__(self):
        while True:
            try:
                yield self.read_sync()
            except NotThere:
                return

    def __aiter__(self):
        return self._iterate()

    async def _iterate(self):
        while True:
            try:
                yield await self.read()
            except NotThere:
                return
