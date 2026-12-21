from __future__ import annotations

import math
from typing import Any

from .format_v import _format_v


def _parse_float(s: str) -> float | None:
    """Go strconv.ParseFloat에 가깝게 s를 읽는다. 파이썬 float()만 받는 앞뒤 공백과 밑줄은 거른다."""
    if s != s.strip() or "_" in s:
        return None
    try:
        return float(s)
    except ValueError:
        return None


def _numbers(lhs: Any, rhs: Any) -> tuple[float, float, bool]:
    """lhs·rhs를 "%v" 꼴에서 float로 읽는다(Go numbers). 어느 쪽이든 읽지 못하거나 NaN·±Inf면 False."""
    fv = _parse_float(_format_v(lhs))
    tv = _parse_float(_format_v(rhs))
    if fv is None or tv is None or math.isnan(fv) or math.isnan(tv) or math.isinf(fv) or math.isinf(tv):
        return 0.0, 0.0, False
    return fv, tv, True
