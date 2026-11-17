"""Compatibility import path for the original Core Py condition types.

The single implementation is gyldan_core.query, also re-exported by Core Py.
"""

from .query import Bound, Condition, ConditionKind, Look, LookKind, Test, TestKind

__all__ = [
    "Bound",
    "Condition",
    "ConditionKind",
    "Look",
    "LookKind",
    "Test",
    "TestKind",
]
