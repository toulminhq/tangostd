from __future__ import annotations

import math
from typing import Any, Iterable, Optional

from toulmin import Context, Specs


def _arg_num(ctx: Context, specs: Specs, name: str) -> float:
    """입력 name을 수로 읽는다(Go argNum). int·float만(bool·None 제외), NaN·±Inf는 오류."""
    v, ok = specs.get(ctx, name)
    if not ok:
        raise ValueError(f'feature: missing input "{name}"')
    if isinstance(v, bool) or not isinstance(v, (int, float)):
        raise TypeError(f'feature: input "{name}": want a number, got {type(v).__name__}')
    n = float(v)
    if math.isnan(n) or math.isinf(n):
        raise ValueError(f'feature: input "{name}": {n} is not a finite number')
    return n


def _spec_of(specs: Optional[Iterable[Any]], typ: type) -> Any:
    """specs에서 형이 typ인 첫 원소를 돌려준다. 없으면 None(Go specOf)."""
    for sp in specs or ():
        if isinstance(sp, typ):
            return sp
    return None


def _same_attr(a: Any, b: Any) -> bool:
    """a와 b가 같은 형이고 같은지(Go sameAttr). 둘 다 None이면 같다.
    list·dict·set은 Go의 비교 불가 형(slice·map)처럼 늘 다르다."""
    if a is None or b is None:
        return a is None and b is None
    if type(a) is not type(b) or isinstance(a, (list, dict, set, bytearray)):
        return False
    return a == b


def _hash_percentage(user_id: str) -> float:
    """사용자 ID를 [0, 1)의 결정적 값으로 옮긴다(FNV-1a 32비트, Go hashPercentage)."""
    h = 0x811C9DC5
    for b in user_id.encode():
        h ^= b
        h = (h * 0x01000193) & 0xFFFFFFFF
    return h / float(1 << 32)
