from __future__ import annotations

import math

from tangine import Context, Specs, arg


def _num_arg(ctx: Context, specs: Specs, name: str) -> float:
    """필수 입력 name을 수로 읽는다(Go numArg). int·float만, NaN·±Inf는 오류."""
    v = arg(ctx, specs, name)
    if isinstance(v, bool) or not isinstance(v, (int, float)):
        raise TypeError(f'approve: input "{name}": want a number, got {type(v).__name__}')
    n = float(v)
    if math.isnan(n) or math.isinf(n):
        raise ValueError(f'approve: input "{name}": {n} is not a finite number')
    return n
