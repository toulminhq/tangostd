from __future__ import annotations

from typing import Any

from .contains_equal import _contains_equal
from .contains_string import _contains_string
from .format_v import _format_v
from .in_comma_list import _in_comma_list
from .is_nil import _is_nil


def _is_member(lhs: Any, ok: bool, rhs: Any) -> bool:
    """tangdown eval.isInVals를 배열로 넓힌 것(Go isMember). 값이 없거나 None인 lhs는 원소가 아니다.
    string_list()가 있는 rhs(StringListSpec)는 lhs의 "%v" 꼴과 정확히 비교하고, list·tuple은
    원소 하나가 Equals 규칙으로 lhs와 같으면 원소다. 그 밖의 rhs는 "%v" 꼴의 쉼표 목록이다."""
    if not ok or _is_nil(lhs):
        return False
    string_list = getattr(rhs, "string_list", None)
    if callable(string_list):
        return _contains_string(string_list(), _format_v(lhs))
    if isinstance(rhs, (list, tuple)):
        return _contains_equal(lhs, rhs)
    return _in_comma_list(_format_v(lhs), _format_v(rhs))
