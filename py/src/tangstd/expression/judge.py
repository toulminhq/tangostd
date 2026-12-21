from __future__ import annotations

from typing import Any

from tangine import Context, Specs, opt_arg

from .decide import _decide


def _judge(ctx: Context, specs: Specs, op: str, rhs_name: str, negate: bool) -> tuple[float, Any]:
    """왼쪽 "value"를 Specs.get으로 읽는다(None도 판단할 값). 입력이 없으면 tangdown의
    값 없음(ok=False). rhs_name이 있으면 오른쪽을 opt_arg로 읽고, 실패하면 None이다(Go judge)."""
    lhs, ok = Specs.get(specs or Specs(), ctx, "value")
    rhs = None
    if rhs_name != "":
        try:
            rhs = opt_arg(ctx, specs or Specs(), rhs_name)
        except (ValueError, TypeError):
            rhs = None
    return _decide(op, lhs, ok, rhs, rhs_name != "", negate)
