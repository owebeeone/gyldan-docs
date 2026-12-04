"""Graph selections over a captured view, and their deltas between versions.

A selection is a tree of set expressions over instance identities: scans,
reference paths followed outward or inward, set algebra and filters, with
session parameters bound at evaluation. A `Selection` names rules; each rule
delivers its records at a detail level. The application ontology is never
known here: concepts and properties are named and resolved in the view.

`evaluate(handle, selection, params)` runs a selection. A provider that
evaluates selections natively offers the private hook `_evaluate_graph`
(native Shared does, through gyldan/core/graph.h); otherwise, or with
`reference=True`, the selection runs here through the public provider
interface, which works for every provider and defines the reference
semantics. `delta(...)` compares a selection's results at two versions of one
handle.

Status: first-stage reference implementation for the lens conformance plan
(dev-docs/LENS_CONFORMANCE_PLAN.md and dev-docs/LENS_QUERY_DESIGN.md in the
workspace root). The operator set is a proposal under review.
"""

import asyncio
from dataclasses import dataclass, field
from enum import Enum
from types import MappingProxyType
from typing import NamedTuple
from uuid import UUID

from .conditions import Condition, Test
from .errors import MigrationFailed, NotAcceptable, NotThere
from .values import ROOT_CONCEPT_ID, LayerChange, PropertyType, PropertyValue

__all__ = [
    "Advance",
    "Compare",
    "Dependencies",
    "Tracked",
    "advance",
    "changes_between",
    "evaluate_tracked",
    "touched_slots",
    "watch_selection",
    "Detail",
    "Direction",
    "Except",
    "Exists",
    "Follow",
    "Ids",
    "Intersect",
    "Param",
    "Record",
    "Rule",
    "Scan",
    "Selection",
    "SelectionDelta",
    "SelectionResult",
    "Step",
    "Union",
    "Where",
    "delta",
    "evaluate",
    "evaluate_set",
]


class Direction(Enum):
    OUT = "out"
    IN = "in"


class Detail(Enum):
    REF = 0
    SUMMARY = 1
    FULL = 2


@dataclass(frozen=True)
class Param:
    """A session parameter: an instance identity or a set of them."""

    name: str


@dataclass(frozen=True)
class Step:
    """One reference hop.

    OUT reads `property` on each current record and moves to its target.
    IN moves to the records of `concept` whose `property` names a current
    record. `where` filters the records reached by this step.
    """

    property: str
    direction: Direction = Direction.OUT
    concept: str | None = None
    where: "Predicate | None" = None

    def __post_init__(self):
        if self.direction is Direction.IN and self.concept is None:
            raise NotAcceptable("inward_step_needs_concept")


@dataclass(frozen=True)
class Ids:
    """Explicit identities and parameters."""

    items: tuple = ()


@dataclass(frozen=True)
class Scan:
    """Every instance of a concept, including derived concepts, optionally filtered."""

    concept: str
    where: Condition | None = None


@dataclass(frozen=True)
class Follow:
    """Records reached from `source` by repeating `steps` `min_repeat`..`max_repeat` times.

    `max_repeat=None` repeats until no new record is reached. With
    `include_source`, the source records are part of the result. `fanout`
    keeps, for each source record, at most that many reached records in
    identity order.
    """

    source: object
    steps: tuple
    min_repeat: int = 1
    max_repeat: int | None = 1
    include_source: bool = False
    fanout: int | None = None

    def __post_init__(self):
        if not self.steps or self.min_repeat < 0 or (
            self.max_repeat is not None and self.max_repeat < max(self.min_repeat, 1)
        ):
            raise NotAcceptable("invalid_follow")
        if self.fanout is not None and self.fanout < 1:
            raise NotAcceptable("invalid_fanout")


@dataclass(frozen=True)
class Union:
    parts: tuple


@dataclass(frozen=True)
class Intersect:
    parts: tuple


@dataclass(frozen=True)
class Except:
    left: object
    right: object


@dataclass(frozen=True)
class Exists:
    """True when following `steps` from the record reaches a record; negate for absence."""

    steps: tuple
    negate: bool = False


@dataclass(frozen=True)
class Compare:
    """Compares the identities reached by two paths from the same record."""

    left: tuple
    right: tuple
    equal: bool = True


@dataclass(frozen=True)
class Where:
    source: object
    predicate: object


@dataclass(frozen=True)
class Rule:
    """A named part of a selection, delivered at one detail level."""

    name: str
    set: object
    detail: Detail = Detail.FULL


@dataclass(frozen=True)
class Selection:
    """Rules plus the fields that make up a summary for each concept name."""

    rules: tuple
    summaries: MappingProxyType = field(default_factory=lambda: MappingProxyType({}))

    def __post_init__(self):
        names = [rule.name for rule in self.rules]
        if len(names) != len(set(names)):
            raise NotAcceptable("duplicate_rule")
        object.__setattr__(self, "summaries", MappingProxyType(dict(self.summaries)))


Predicate = Condition | Exists | Compare


class Record(NamedTuple):
    """One delivered record.

    `values` are the projected fields. `changes` are the record's last change
    in each layer of the view that changed it, in the view's layer order: a
    client's edit precondition. A `REF` delivery carries no values and no
    changes. `rules` names the rules that reached the record, in selection
    order, so a client can tell a record leaving its focus rule from one whose
    values changed.
    """

    concept: str
    detail: "Detail"
    values: MappingProxyType
    changes: tuple = ()
    rules: tuple = ()


@dataclass(frozen=True)
class SelectionResult:
    """Selected records: identity -> `Record`."""

    version: object
    records: MappingProxyType

    def details(self):
        return {identity: entry[1] for identity, entry in self.records.items()}


@dataclass(frozen=True)
class SelectionDelta:
    """Changes in a selection between two versions of one handle."""

    from_version: object
    to_version: object
    added: MappingProxyType
    removed: frozenset
    updated: MappingProxyType


class _View:
    """Memoised reads through the public provider interface."""

    def __init__(self, handle, params):
        self.handle = handle
        self.params = params
        self._concepts = {}
        self._concept_of = {}
        self._values = {}
        # The read set: what this evaluation depended on (see Dependencies).
        self.reads = set()
        self.whole = set()
        self.inward = set()
        self.scans = set()

    def concept_id(self, name):
        if name not in self._concepts:
            self._concepts[name] = self.handle.get_concept(name).get_instance_id()
        return self._concepts[name]

    def concept_of(self, identity):
        if identity not in self._concept_of:
            self._concept_of[identity] = self.handle.get_instance(identity).get_concept_id()
        return self._concept_of[identity]

    def value(self, identity, prop):
        key = (identity, prop)
        self.reads.add(key)
        if key not in self._values:
            # A record whose concept does not define `prop` simply has no value.
            try:
                instance = self.handle.get_instance(identity)
                self._values[key] = instance.get_property_or(prop, None)
            except (NotThere, NotAcceptable) as error:
                if (
                    isinstance(error, MigrationFailed)
                    or error.reason.startswith("migration_")
                    or error.reason in {"invalid_migration", "invalid_migration_result"}
                ):
                    raise
                self._values[key] = None
        return self._values[key]

    def param(self, name):
        if name not in self.params:
            raise NotThere("parameter")
        value = self.params[name]
        return {value} if isinstance(value, str) else set(value)


def _step(view, records, step):
    reached = set()
    if step.direction is Direction.OUT:
        for identity in records:
            value = view.value(identity, step.property)
            if value is not None and value.property_type is PropertyType.CONCEPT_INSTANCE:
                if value.value is not None:
                    reached.add(value.value)
    elif records:
        targets = tuple(
            PropertyValue(identity, PropertyType.CONCEPT_INSTANCE) for identity in sorted(records)
        )
        condition = Condition.leaf(step.property, Test.one_of(targets))
        concept = view.concept_id(step.concept)
        view.inward.add((concept, step.property))
        cursor = view.handle.find(concept, condition)
        reached = {instance.get_instance_id() for instance in cursor}
    if step.where is not None:
        reached = {identity for identity in reached if _holds(view, identity, step.where)}
    return reached


def _path(view, records, steps):
    for step in steps:
        records = _step(view, records, step)
        if not records:
            break
    return records


def _holds(view, identity, predicate):
    if isinstance(predicate, Exists):
        found = bool(_path(view, {identity}, predicate.steps))
        return found != predicate.negate
    if isinstance(predicate, Compare):
        same = _path(view, {identity}, predicate.left) == _path(view, {identity}, predicate.right)
        return same == predicate.equal
    if isinstance(predicate, Condition):
        return _condition_holds(view, identity, predicate)
    raise NotAcceptable("invalid_predicate")


def _condition_properties(condition):
    if condition.look is not None and condition.look.property_name is not None:
        yield condition.look.property_name
    for child in condition.children:
        yield from _condition_properties(child)


def _condition_holds(view, identity, condition):
    for prop in _condition_properties(condition):
        view.reads.add((identity, prop))
    concept = view.concept_of(identity)
    matched = view.handle.find(concept, Condition.all_of(condition))
    return identity in {instance.get_instance_id() for instance in matched}


def _follow(view, node, source):
    def walk(start):
        reached = set(start) if node.include_source else set()
        frontier = set(start)
        seen = set(start)
        depth = 0
        while frontier and (node.max_repeat is None or depth < node.max_repeat):
            frontier = _path(view, frontier, node.steps)
            depth += 1
            if node.max_repeat is None:
                frontier -= seen
            seen |= frontier
            if depth >= node.min_repeat:
                reached |= frontier
        return reached

    if node.fanout is None:
        return walk(source)
    result = set()
    for identity in source:
        result |= set(sorted(walk({identity}))[: node.fanout])
    return result


def evaluate_set(handle, node, params=None, _view=None):
    """The identities selected by one set expression in `handle`'s view."""
    view = _view or _View(handle, dict(params or {}))
    if isinstance(node, Ids):
        found = set()
        for item in node.items:
            found |= view.param(item.name) if isinstance(item, Param) else {item}
        return found
    if isinstance(node, Param):
        return view.param(node.name)
    if isinstance(node, Scan):
        concept = view.concept_id(node.concept)
        view.scans.add(concept)
        cursor = (
            view.handle.instances_of(concept)
            if node.where is None
            else view.handle.find(concept, node.where)
        )
        return {instance.get_instance_id() for instance in cursor}
    if isinstance(node, Follow):
        return _follow(view, node, evaluate_set(handle, node.source, _view=view))
    if isinstance(node, Union):
        found = set()
        for part in node.parts:
            found |= evaluate_set(handle, part, _view=view)
        return found
    if isinstance(node, Intersect):
        parts = [evaluate_set(handle, part, _view=view) for part in node.parts]
        return set.intersection(*parts) if parts else set()
    if isinstance(node, Except):
        return evaluate_set(handle, node.left, _view=view) - evaluate_set(
            handle, node.right, _view=view
        )
    if isinstance(node, Where):
        source = evaluate_set(handle, node.source, _view=view)
        return {identity for identity in source if _holds(view, identity, node.predicate)}
    raise NotAcceptable("invalid_set")


def _lineage(descriptors, concept_id):
    """The concept and every concept it extends, from a schema descriptor graph."""
    found, pending = set(), [concept_id]
    while pending:
        current = pending.pop()
        if current in found or current not in descriptors:
            continue
        found.add(current)
        pending.extend(descriptors[current].parents)
    return found


def _fields(view, identity, detail, summaries):
    if detail is Detail.REF:
        return MappingProxyType({})
    concept_id = view.concept_of(identity)
    concept = view.handle.get_instance(concept_id)
    # Reading a concept's definitions reads the concept and definition records
    # as a whole: any change to them can change what is projected.
    view.whole.add(concept_id)
    if detail is Detail.FULL:
        definitions = concept.get_property_definitions()
        view.whole.update(
            definition.get_instance_id() for definition in definitions.values()
        )
        # Inherited definitions come from ancestor concepts; a definition added
        # to an ancestor changes this projection without touching this concept.
        # The schema graph also reaches reference targets, which do not.
        view.whole.update(_lineage(view.handle.schema(concept_id), concept_id))
        names = sorted(definitions)
    else:
        names = list(summaries.get(concept.get_property_or("name", None).value, ()))
    values = {}
    for name in names:
        value = view.value(identity, name)
        if value is not None:
            values[name] = value
    return MappingProxyType(values)


def _changes(view, identity, detail):
    """The record's last change in each layer of the view, in layer order."""
    if detail is Detail.REF:
        return ()
    # Any write to the record moves its latest change.
    view.whole.add(identity)
    found = {}
    for branch in view.handle.get_version()._branches(distinct=True):
        try:
            change = view.handle.last_change_number(identity, path=branch.path)
        except NotThere:
            continue
        found[change] = None
    return tuple(found)


def _native(handle, selection, params):
    """Evaluate through the provider's native hook, or None when it has none."""
    hook = getattr(handle, "_evaluate_graph", None)
    if hook is None:
        return None
    version, rows, found, state = hook(selection, dict(params or {}))
    result = SelectionResult(version, MappingProxyType(_records(rows)))
    return result, Dependencies(*found), state


def _records(rows):
    return {
        identity: Record(
            concept, Detail(level), MappingProxyType(values),
            tuple(LayerChange(layer, number) for layer, number in changes), tuple(rules),
        )
        for identity, (concept, level, values, changes, rules) in rows.items()
    }


def evaluate(handle, selection, params=None, *, reference=False):
    """Evaluate every rule; a record reached by several rules keeps its highest detail.

    With `reference=True` the selection runs through the public provider
    interface even when the provider can evaluate it natively.
    """
    if not reference and (native := _native(handle, selection, params)) is not None:
        return native[0]
    return _evaluate(_View(handle, dict(params or {})), selection)


def _evaluate(view, selection):
    handle = view.handle
    detail, rules = {}, {}
    for rule in selection.rules:
        for identity in evaluate_set(handle, rule.set, _view=view):
            if identity not in detail or rule.detail.value > detail[identity].value:
                detail[identity] = rule.detail
            rules.setdefault(identity, []).append(rule.name)
    records = {
        identity: Record(
            view.concept_of(identity),
            level,
            _fields(view, identity, level, selection.summaries),
            _changes(view, identity, level),
            tuple(rules[identity]),
        )
        for identity, level in detail.items()
    }
    return SelectionResult(handle.get_version(), MappingProxyType(records))


def delta(handle, selection, from_version, to_version, params=None, *, reference=False):
    """Records added, removed and updated between two versions of `handle`.

    A record is updated when its detail level, any projected value, its latest
    changes or the rules reaching it differ.
    Both versions are evaluated in full; history is always queryable.
    """
    before = evaluate(handle.at(from_version), selection, params, reference=reference).records
    after = evaluate(handle.at(to_version), selection, params, reference=reference).records
    return _diff(before, after, from_version, to_version)


def _diff(before, after, from_version, to_version):
    added = {identity: entry for identity, entry in after.items() if identity not in before}
    removed = frozenset(identity for identity in before if identity not in after)
    updated = {
        identity: entry
        for identity, entry in after.items()
        if identity in before and before[identity] != entry
    }
    return SelectionDelta(
        from_version,
        to_version,
        MappingProxyType(added),
        removed,
        MappingProxyType(updated),
    )


@dataclass(frozen=True)
class Dependencies:
    """What one evaluation read, so a later change can be tested against it.

    `reads` are (instance, property) slots read; `whole` are records read as a
    whole (concepts and property definitions behind a projection); `inward`
    are (concept, property) pairs searched by inward steps, where any record of
    that concept gaining or losing that reference can change the result;
    `scans` are concepts whose instances were enumerated.
    """

    reads: frozenset
    whole: frozenset
    inward: frozenset
    scans: frozenset


@dataclass(frozen=True)
class Tracked:
    """A selection result plus the dependencies of the evaluation that made it."""

    selection: Selection
    params: MappingProxyType
    result: SelectionResult
    dependencies: Dependencies
    # A native provider's own state for this result, used by `advance`.
    native: object = field(default=None, compare=False, repr=False)


@dataclass(frozen=True)
class Advance:
    """The outcome of moving a tracked selection to a newer version."""

    delta: SelectionDelta
    tracked: Tracked
    affected: bool
    # Native advance only: (nodes evaluated, nodes reused, projections
    # evaluated, projections reused).
    work: tuple | None = None


def evaluate_tracked(handle, selection, params=None, *, reference=False):
    """Evaluate a selection and record what it depended on."""
    params = MappingProxyType(dict(params or {}))
    if not reference and (native := _native(handle, selection, params)) is not None:
        return Tracked(selection, params, *native)
    view = _View(handle, dict(params))
    result = _evaluate(view, selection)
    dependencies = Dependencies(
        frozenset(view.reads), frozenset(view.whole),
        frozenset(view.inward), frozenset(view.scans),
    )
    return Tracked(selection, params, result, dependencies)


def _occurrence_ranges(from_version, to_version):
    """Monotone local ranges when the two captures have the same DAG shape.

    Canonical node indices identify occurrences only while that shape stays
    fixed. Splitting or coalescing a shared subview, changing links, or moving
    a cutoff backwards requires evaluating the new view in full.
    """
    before, after = from_version.graph.nodes, to_version.graph.nodes
    if len(before) != len(after):
        return None
    ranges = []
    for old, new in zip(before, after):
        if (old.handle != new.handle or old.links != new.links
                or old.change > new.change):
            return None
        ranges.append((str(UUID(bytes=new.handle)), old.change, new.change))
    return ranges


def _layer_changes(from_version, to_version):
    """Writes newly admitted by each occurrence, deduplicated by local coordinate.

    For captures whose occurrences cannot be paired, include both captures'
    local histories conservatively. A slot set cannot describe precedence
    changes on its own; `advance` evaluates those captures in full.
    """
    ranges = _occurrence_ranges(from_version, to_version)
    if ranges is None:
        ranges = [(layer.handle_uuid, -1, layer.change_number)
                  for version in (from_version, to_version) for layer in version.layers]
    intervals = {}
    for handle, start, end in ranges:
        if start < end:
            intervals.setdefault(handle, []).append((start + 1, end))
    for handle, spans in intervals.items():
        emitted = -1
        for start, end in sorted(spans):
            for number in range(max(start, emitted + 1), end + 1):
                yield LayerChange(handle, number)
            emitted = max(emitted, end)


def touched_slots(handle, from_version, to_version):
    """Property slots changed between two versions, across every visible layer."""
    return changes_between(handle, from_version, to_version)[0]


def changes_between(handle, from_version, to_version):
    """(slots written, instances created) between two versions, across every visible layer."""
    slots, created = set(), set()
    for change in _layer_changes(from_version, to_version):
        try:
            slots.update(handle.changed_properties(change))
            created.update(handle.created_instances(change))
        except NotThere:
            continue
    return slots, created


def _affects(handle, dependencies, slots, created=()):
    reads, whole = dependencies.reads, dependencies.whole
    concepts = {}

    def concept_of(identity):
        if identity not in concepts:
            try:
                concepts[identity] = handle.get_instance(identity).get_concept_id()
            except NotThere:
                concepts[identity] = None
        return concepts[identity]

    def is_a(identity, ancestor):
        concept = concept_of(identity)
        return concept is not None and handle.concept_is_a(concept, ancestor)

    def migration_affects(subject):
        searched = dependencies.scans | {concept for concept, _ in dependencies.inward}
        return (
            any(
                handle.concept_is_a(concept, subject)
                or handle.concept_is_a(subject, concept)
                for concept in searched
            )
            or any(is_a(identity, subject) for identity, _ in reads)
            or any(is_a(identity, subject) for identity in whole)
        )

    for slot in slots:
        record, prop = slot.record_id, slot.property_name
        if (record, prop) in reads or record in whole:
            return True
        # Publishing a head can change effective values before any records are written.
        if (
            prop == "migration_head"
            and concept_of(record) == ROOT_CONCEPT_ID
            and migration_affects(record)
        ):
            return True
        if any(prop == wanted and is_a(record, concept) for concept, wanted in dependencies.inward):
            return True
        if any(is_a(record, concept) for concept in dependencies.scans):
            return True
    # A new instance with no slot set still joins every scan of its concept.
    return any(
        is_a(record, concept) for record in created for concept in dependencies.scans
    )


def _changed(found):
    return bool(found.added or found.removed or found.updated)


async def watch_selection(changes, handle, selection, params=None, *, since=None):
    """Yield a SelectionDelta whenever a change affects the selection.

    `changes` is an open change handle (`gyldan_core.changes.ChangeHandle`) on
    the same database handle as `handle`, a live reader. Without `since`, the
    first item adds the whole current selection. With `since`, a version the
    consumer stored after acknowledging a delivery, the first item covers
    everything between that version and now, so nothing is missed across a
    restart. Evaluation runs in a worker thread, off the event loop.
    """
    if since is None:
        tracked = await asyncio.to_thread(evaluate_tracked, handle, selection, params)
        yield _diff({}, tracked.result.records, None, tracked.result.version)
    else:
        tracked = await asyncio.to_thread(
            evaluate_tracked, handle.at(since), selection, params
        )
        moved = await asyncio.to_thread(advance, handle, tracked)
        tracked = moved.tracked
        if _changed(moved.delta):
            yield moved.delta
    async for change in changes:
        moved = await asyncio.to_thread(advance, handle, tracked, change.version)
        tracked = moved.tracked
        if _changed(moved.delta):
            yield moved.delta


def advance(handle, tracked, to_version=None):
    """Move a tracked selection to `to_version` (default: the handle's current view).

    When no changed slot meets the tracked dependencies, the result is reused
    and the delta is empty without evaluating the selection again. Otherwise
    the selection is evaluated at the new version and compared. Providers
    report every slot a commit writes (`changed_properties`) and every instance
    it creates (`created_instances`). Captures whose occurrences cannot be
    paired monotonically are evaluated in full, including changes to graph
    sharing, parent links, precedence, and backwards cutoffs.

    A tracked result from a native provider is advanced natively: only the
    operator nodes and projections whose read sets the changes meet are
    evaluated again, and `Advance.work` says how much was reused.
    """
    from_version = tracked.result.version
    to_version = handle.get_version() if to_version is None else to_version
    target = handle.at(to_version)
    hook = getattr(target, "_advance_graph", None)
    if tracked.native is not None and hook is not None:
        return _advance_native(hook, tracked, from_version)
    classified = _occurrence_ranges(from_version, to_version) is not None
    slots, created = changes_between(handle, from_version, to_version) if classified else ((), ())
    if classified and not _affects(target, tracked.dependencies, slots, created):
        moved = Tracked(
            tracked.selection, tracked.params,
            SelectionResult(to_version, tracked.result.records), tracked.dependencies,
        )
        return Advance(_diff({}, {}, from_version, to_version), moved, False)
    fresh = evaluate_tracked(target, tracked.selection, tracked.params)
    change = _diff(tracked.result.records, fresh.result.records, from_version, to_version)
    return Advance(change, fresh, True)


def _advance_native(hook, tracked, from_version):
    affected, version, added, removed, updated, found, state, work = hook(
        tracked.selection, dict(tracked.params), tracked.native
    )
    added, updated = _records(added), _records(updated)
    records = {
        identity: entry for identity, entry in tracked.result.records.items()
        if identity not in removed
    }
    records.update(added)
    records.update(updated)
    dependencies = tracked.dependencies if found is None else Dependencies(*found)
    moved = Tracked(
        tracked.selection, tracked.params,
        SelectionResult(version, MappingProxyType(records)), dependencies, state,
    )
    change = SelectionDelta(
        from_version, version, MappingProxyType(added), frozenset(removed),
        MappingProxyType(updated),
    )
    return Advance(change, moved, affected, tuple(work))
