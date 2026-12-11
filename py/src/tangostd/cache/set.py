from __future__ import annotations

from toulmin import Context, Specs, arg

from .require_model import _require_model


def set(ctx: Context, specs: Specs) -> None:
    """key 아래 value를 ttl초 동안 패키지 모델에 저장하는 do(Go Set). 입력: key, value(str),
    ttl(int 초). 입력이 없거나 형이 틀리거나 모델이 실패하면, init 전이면 오류."""
    key = arg(ctx, specs, "key", str)
    value = arg(ctx, specs, "value", str)
    ttl = arg(ctx, specs, "ttl", int)
    _require_model().set(key, value, float(ttl))
