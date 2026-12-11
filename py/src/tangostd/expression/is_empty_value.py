from __future__ import annotations

from typing import Any

from .format_v import _format_v
from .is_nil import _is_nil


def _is_empty_value(v: Any) -> bool:
    """"is empty"의 빈 값인지(Go isEmptyValue): None, 길이 0인 list·tuple·dict·set, "%v" 꼴이 ""인 값."""
    if _is_nil(v):
        return True
    if isinstance(v, (list, tuple, dict, set, frozenset)):
        return len(v) == 0
    return _format_v(v) == ""
