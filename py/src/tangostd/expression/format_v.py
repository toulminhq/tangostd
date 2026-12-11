from __future__ import annotations

import math
from decimal import Decimal
from typing import Any


def _format_v(v: Any) -> str:
    """Go fmt "%v" 꼴 문자열. 비교 규칙을 Go 판과 같게 하려고 쓴다.

    None → "<nil>", bool → "true"/"false", float → Go 최단 %v(지수가 -4 미만이거나
    21 이상이면 1e+21 꼴), list/tuple → "[a b]", dict → "map[k:v ...]"(키 정렬),
    그 밖은 str(v).
    """
    if v is None:
        return "<nil>"
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, float):
        return _format_float(v)
    if isinstance(v, (list, tuple)):
        return "[" + " ".join(_format_v(x) for x in v) + "]"
    if isinstance(v, dict):
        items = sorted(v.items(), key=lambda kv: _format_v(kv[0]))
        return "map[" + " ".join(f"{_format_v(k)}:{_format_v(x)}" for k, x in items) + "]"
    return str(v)


def _format_float(f: float) -> str:
    if math.isnan(f):
        return "NaN"
    if math.isinf(f):
        return "+Inf" if f > 0 else "-Inf"
    if f == 0:
        return "-0" if math.copysign(1, f) < 0 else "0"
    d = Decimal(repr(f))
    sign, digits, exponent = d.as_tuple()
    ds = "".join(map(str, digits)).rstrip("0") or "0"
    exp = len(digits) + exponent - 1
    s = "-" if sign else ""
    if exp < -4 or exp >= 21:
        mant = ds[0] + ("." + ds[1:] if len(ds) > 1 else "")
        return f"{s}{mant}e{'-' if exp < 0 else '+'}{abs(exp):02d}"
    if exp < 0:
        return s + "0." + "0" * (-exp - 1) + ds
    if len(ds) <= exp + 1:
        return s + ds + "0" * (exp + 1 - len(ds))
    return s + ds[:exp + 1] + "." + ds[exp + 1:]
