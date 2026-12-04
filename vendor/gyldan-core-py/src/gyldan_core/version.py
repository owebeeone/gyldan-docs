"""Exact, immutable captured views and their canonical TAUT representation."""
import base64
from dataclasses import dataclass, field
from uuid import UUID

from ._generated.api import CaptureGraph, CaptureLink, CaptureNode, SCHEMA
from ._generated.taut.wire import codec
from .errors import NotAcceptable, NotThere
from .values import HandleEnum, LayerChange


@dataclass(frozen=True)
class Branch:
    path: tuple[str, ...]
    layer: LayerChange
    mode: HandleEnum | None


def _walk(nodes, root):
    """Yield entry and exit once per distinct subview, preserving link order."""
    seen = set()
    stack = [(root, False)]
    while stack:
        index, exiting = stack.pop()
        if exiting:
            yield index, True
        elif index not in seen:
            seen.add(index)
            yield index, False
            stack.append((index, True))
            stack.extend((target, False) for _, target in reversed(nodes[index][2]))


def _graph(nodes):
    return CaptureGraph([CaptureNode(handle, change, [CaptureLink(*link) for link in links])
                         for handle, change, links in nodes])


@dataclass(frozen=True, slots=True, init=False)
class Version:
    _bytes: bytes
    _nodes: tuple = field(repr=False, compare=False)
    layers: tuple[LayerChange, ...] = field(compare=False)

    def __init__(self, graph: CaptureGraph):
        if (not isinstance(graph, CaptureGraph) or not isinstance(graph.nodes, (tuple, list))
                or not graph.nodes):
            raise NotAcceptable("invalid_version")
        nodes = []
        coordinates = []
        unique = set()
        for node in graph.nodes:
            if (not isinstance(node, CaptureNode) or type(node.handle) is not bytes
                    or len(node.handle) != 16 or type(node.change) is not int
                    or not 0 <= node.change < 2**64 or not isinstance(node.links, (list, tuple))):
                raise NotAcceptable("invalid_version")
            links = []
            parents = set()
            for edge in node.links:
                if (not isinstance(edge, CaptureLink) or type(edge.mode) is not int
                        or edge.mode not in (0, 1) or type(edge.target) is not int
                        or not 0 <= edge.target < len(nodes)):
                    raise NotAcceptable("invalid_version")
                parent = nodes[edge.target][0]
                if parent in parents:
                    raise NotAcceptable("invalid_version")
                parents.add(parent)
                links.append((edge.mode, edge.target))
            identity = (node.handle, node.change, tuple(links))
            if identity in unique:
                raise NotAcceptable("invalid_version")
            unique.add(identity)
            nodes.append(identity)
            coordinates.append(LayerChange(str(UUID(bytes=node.handle)), node.change))
        traversal = tuple(_walk(nodes, len(nodes) - 1))
        if [i for i, exiting in traversal if exiting] != list(range(len(nodes))):
            raise NotAcceptable("invalid_version")
        rows = [dict(handle=h, change=c, links=[dict(mode=m, target=t) for m, t in links])
                for h, c, links in nodes]
        object.__setattr__(self, "_bytes", codec.encode(SCHEMA, "CaptureGraph", {"nodes": rows}))
        object.__setattr__(self, "_nodes", tuple(nodes))
        object.__setattr__(self, "layers", tuple(coordinates[i] for i, exiting in traversal if not exiting))

    @property
    def graph(self) -> CaptureGraph:
        # Generated stdlib records are mutable. Export an owned copy.
        return _graph(self._nodes)

    def to_bytes(self) -> bytes:
        return self._bytes

    @classmethod
    def from_bytes(cls, raw: bytes):
        try:
            data = codec.decode(SCHEMA, "CaptureGraph", raw)
            nodes = [(row["handle"], row["change"],
                      [(edge["mode"], edge["target"]) for edge in row["links"]])
                     for row in data["nodes"]]
            result = cls(_graph(nodes))
            if type(raw) is not bytes or result.to_bytes() != raw:
                raise ValueError
            return result
        except (ValueError, KeyError, TypeError, IndexError) as error:
            raise NotAcceptable("invalid_version") from error

    def to_text(self) -> str:
        return base64.urlsafe_b64encode(self._bytes).rstrip(b"=").decode("ascii")

    @classmethod
    def from_text(cls, text: str):
        try:
            if type(text) is not str:
                raise ValueError
            data = base64.b64decode(text + "=" * (-len(text) % 4), altchars=b"-_", validate=True)
            result = cls.from_bytes(data)
            if result.to_text() != text:
                raise ValueError
            return result
        except ValueError as error:
            raise NotAcceptable("invalid_version") from error

    @classmethod
    def compose(cls, root: LayerChange, parents=()):
        if not isinstance(root, LayerChange):
            raise NotAcceptable("invalid_version")
        nodes = []
        indices = {}
        edges = []
        for mode, version in parents:
            if not isinstance(mode, HandleEnum) or not isinstance(version, cls):
                raise NotAcceptable("invalid_version")
            mapping = []
            for handle, change, links in version._nodes:
                key = (handle, change, tuple((m, mapping[t]) for m, t in links))
                if key not in indices:
                    indices[key] = len(nodes)
                    nodes.append(key)
                mapping.append(indices[key])
            edges.append((int(mode is HandleEnum.COW), mapping[-1]))
        nodes.append((UUID(root.handle_uuid).bytes, root.change_number, tuple(edges)))
        return cls(_graph(nodes))

    def subview(self, index: int):
        if type(index) is not int or not 0 <= index < len(self._nodes):
            raise NotThere("unknown_branch")
        if index == len(self._nodes) - 1:
            return self
        nodes = []
        mapping = {}
        for i, exiting in _walk(self._nodes, index):
            if exiting:
                h, c, links = self._nodes[i]
                mapping[i] = len(nodes)
                nodes.append((h, c, tuple((m, mapping[t]) for m, t in links)))
        return Version(_graph(nodes))

    def _branches(self, *, distinct=False, matching_id=None):
        reachable = []
        if matching_id is not None:
            wanted = UUID(matching_id).bytes
            for handle, _, links in self._nodes:
                reachable.append(handle == wanted or any(reachable[t] for _, t in links))
        seen = set()
        stack = [(len(self._nodes) - 1, (), None)]
        while stack:
            i, path, mode = stack.pop()
            if distinct:
                if i in seen:
                    continue
                seen.add(i)
            handle, change, links = self._nodes[i]
            if matching_id is None or handle == wanted:
                yield Branch(path, LayerChange(str(UUID(bytes=handle)), change), mode)
            for m, t in reversed(links):
                if reachable and not reachable[t]:
                    continue
                parent_id = str(UUID(bytes=self._nodes[t][0]))
                stack.append((t, (*path, parent_id), HandleEnum.COW if m else HandleEnum.OVERLAY))

    def branches(self) -> tuple[Branch, ...]:
        return tuple(self._branches())

    def ancestor(self, id=None, *, path=None):
        if (id is None) == (path is None):
            raise NotAcceptable("invalid_branch_selector")
        if path is not None:
            index = len(self._nodes) - 1
            for step in path:
                index = next((t for _, t in self._nodes[index][2]
                              if str(UUID(bytes=self._nodes[t][0])) == step), None)
                if index is None:
                    raise NotThere("unknown_branch")
            return self.subview(index)
        matches = [i for i, node in enumerate(self._nodes) if str(UUID(bytes=node[0])) == id]
        if not matches:
            raise NotThere("unknown_branch")
        if len(matches) > 1:
            fault = NotThere("ambiguous_branch")
            fault.candidates = tuple(self._branches(matching_id=id))
            raise fault
        return self.subview(matches[0])
