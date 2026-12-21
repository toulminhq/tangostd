from __future__ import annotations

from typing import Any

from .compare_numeric import _compare_numeric
from .format_v import _format_v
from .is_empty_value import _is_empty_value
from .is_member import _is_member
from .is_nil import _is_nil


def _compare(op: str, lhs: Any, ok: bool, rhs: Any) -> bool:
    """tangdown 비교 연산자를 적용한다(Go compare). 양쪽은 "%v" 꼴로 비교하고, 값이 없는 lhs
    (ok=False)는 "is empty"만 만족한다. None인 쪽은 비었으며 아무것과도(None과도) 같지 않다.
    "equals ignoring case"는 대소문자 접기(casefold) 비교다. 모르는 연산자는 False."""
    if op == "is empty":
        return not ok or _is_empty_value(lhs)
    if op == "is not empty":
        return ok and not _is_empty_value(lhs)
    if op == "equals":
        return ok and not _is_nil(lhs) and not _is_nil(rhs) and _format_v(lhs) == _format_v(rhs)
    if op == "equals ignoring case":
        return (ok and not _is_nil(lhs) and not _is_nil(rhs)
                and _format_v(lhs).casefold() == _format_v(rhs).casefold())
    if op == "is in":
        return _is_member(lhs, ok, rhs)
    if op in ("is greater than", "is less than", "is at most", "is at least"):
        return ok and _compare_numeric(op, lhs, rhs)
    return False
