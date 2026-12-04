"""GENERATED native Python types — do not edit."""
# Generator build: python-oneof-reference.1; descriptor=1; codec=1; owner=taut.python.foundation
from __future__ import annotations
from dataclasses import dataclass as _taut_dataclass, field as _taut_field
from enum import Enum as _taut_Enum
from typing import ClassVar as _taut_ClassVar
try:
    from gyldan_core._generated.taut.contracts import require_contract as _taut_require_contract
    _taut_require_contract(artifact='schema_071f941d2bbb03c6', descriptor=1, codec=1, capabilities=('descriptors.v1', 'codec.v1', 'oneof.v1', 'bigint.v1'), generator='python-oneof-reference.1')
    from gyldan_core._generated.taut import facts as _taut_facts
    from gyldan_core._generated.taut.descriptors import publish as _taut_publish, MessageDescriptor as _taut_MessageDescriptor
except ImportError as _taut_error:
    raise ImportError('schema_071f941d2bbb03c6: compatible taut foundation required (owner=taut.python.foundation, descriptor=1, codec=1); supply compatible runtime and regenerate/rebind artifacts') from _taut_error

@_taut_dataclass(slots=True)
class CaptureLink:
    DESCRIPTOR: _taut_ClassVar[_taut_MessageDescriptor]
    mode: int
    target: int

@_taut_dataclass(slots=True)
class CaptureNode:
    DESCRIPTOR: _taut_ClassVar[_taut_MessageDescriptor]
    handle: bytes
    change: int
    links: list[CaptureLink]

@_taut_dataclass(slots=True)
class CaptureGraph:
    DESCRIPTOR: _taut_ClassVar[_taut_MessageDescriptor]
    nodes: list[CaptureNode]

SCHEMA = _taut_facts.freeze_schema(_taut_facts.Schema(enums={}, messages={'CaptureLink': _taut_facts.MessageDef(name='CaptureLink', fields=(_taut_facts.FieldDef(name='mode', tag=1, type=_taut_facts.Scalar(kind='int'), optional=False, transient=False, merge=None, options={}, oneof=None, cases=()), _taut_facts.FieldDef(name='target', tag=2, type=_taut_facts.Scalar(kind='int'), optional=False, transient=False, merge=None, options={}, oneof=None, cases=())), reserved_tags=(), reserved_names=(), next_id=None, options={}), 'CaptureNode': _taut_facts.MessageDef(name='CaptureNode', fields=(_taut_facts.FieldDef(name='handle', tag=1, type=_taut_facts.Scalar(kind='bytes'), optional=False, transient=False, merge=None, options={}, oneof=None, cases=()), _taut_facts.FieldDef(name='change', tag=2, type=_taut_facts.Scalar(kind='bigint'), optional=False, transient=False, merge=None, options={}, oneof=None, cases=()), _taut_facts.FieldDef(name='links', tag=3, type=_taut_facts.ListOf(elem=_taut_facts.MsgRef(name='CaptureLink')), optional=False, transient=False, merge=None, options={}, oneof=None, cases=())), reserved_tags=(), reserved_names=(), next_id=None, options={}), 'CaptureGraph': _taut_facts.MessageDef(name='CaptureGraph', fields=(_taut_facts.FieldDef(name='nodes', tag=1, type=_taut_facts.ListOf(elem=_taut_facts.MsgRef(name='CaptureNode')), optional=False, transient=False, merge=None, options={}, oneof=None, cases=()),), reserved_tags=(), reserved_names=(), next_id=None, options={})}, services={}, extensions=(), options={}))
SCHEMA_DESCRIPTOR, BINDING = _taut_publish(
    SCHEMA, {'CaptureLink': CaptureLink, 'CaptureNode': CaptureNode, 'CaptureGraph': CaptureGraph},
    {},
    identity='schema_071f941d2bbb03c6', ir_version=4, external=(),
    attributes={'CaptureLink': {'mode': 'mode', 'target': 'target'}, 'CaptureNode': {'handle': 'handle', 'change': 'change', 'links': 'links'}, 'CaptureGraph': {'nodes': 'nodes'}})

__all__ = ['CaptureLink', 'CaptureNode', 'CaptureGraph', 'SCHEMA', 'SCHEMA_DESCRIPTOR', 'BINDING']
