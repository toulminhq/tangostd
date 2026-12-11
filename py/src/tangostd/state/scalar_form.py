from __future__ import annotations

import math
from decimal import Decimal
from typing import Any


def _scalar_form(v: Any) -> tuple[str, bool]:
    """v의 비교 꼴(Go scalarForm). 문자열(하위형 포함)은 그대로, 정수는 10진, 실수는 지수 없는
    최단 10진. 그래서 5, "5"는 "5"이고 "05", "5.0"은 제 글자 그대로라 다르다. None·bool·그 밖은 ok=False."""
    if isinstance(v, str):
        return str(v), True
    if isinstance(v, bool):
        return "", False
    if isinstance(v, int):
        return str(int(v)), True
    if isinstance(v, float):
        if math.isnan(v):
            return "NaN", True
        if math.isinf(v):
            return ("+Inf" if v > 0 else "-Inf"), True
        s = format(Decimal(repr(v)), "f")
        if "." in s:
            s = s.rstrip("0").rstrip(".")
        return s, True
    return "", False
