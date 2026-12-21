from __future__ import annotations

from decimal import Decimal
from typing import Any

from tangine import Context, Specs


def _is_nil_value(v: Any) -> bool:
    """v가 없음(None)인지(Go isNilValue). 파이썬에는 형 있는 nil이 없다."""
    return v is None


def _format_float(f: float) -> str:
    """Go strconv.FormatFloat(f, 'f', -1, 64)와 같은 꼴: 지수 없는 최단 십진."""
    if f != f:
        return "NaN"
    if f in (float("inf"), float("-inf")):
        return "+Inf" if f > 0 else "-Inf"
    s = format(Decimal(repr(f)), "f")
    if "." in s:
        s = s.rstrip("0").rstrip(".")
    return "0" if s == "-0" and f == 0 else s


def _scalar_form(v: Any) -> tuple[str, bool]:
    """비교 꼴(Go scalarForm): 문자열은 그대로, 정수는 십진, 실수는 지수 없는 십진.
    5, "5"는 같고 "05", "5.0"은 다르다. None, bool, 그 밖의 형은 (\"\", False)."""
    if isinstance(v, bool) or v is None:
        return "", False
    if isinstance(v, str):
        return str(v), True
    if isinstance(v, int):
        return str(int(v)), True
    if isinstance(v, float):
        return _format_float(float(v)), True
    return "", False


def _scalar_arg(ctx: Context, specs: Specs, name: str) -> str:
    """필수 입력 name의 비교 꼴(Go scalarArg). None은 \"\". 없거나 문자열·수가 아니면 ValueError/TypeError."""
    v, ok = specs.get(ctx, name)
    if not ok:
        raise ValueError(f'policy: missing input "{name}"')
    if v is None:
        return ""
    s, ok = _scalar_form(v)
    if not ok:
        raise TypeError(f'policy: input "{name}": want string or number, got {type(v).__name__}')
    return s
