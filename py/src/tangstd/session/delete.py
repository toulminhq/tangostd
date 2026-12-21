from __future__ import annotations

from tangine import Context, Specs, arg

from .require_model import _require_model


def delete(ctx: Context, specs: Specs) -> None:
    """패키지 모델에서 key를 지우는 do(Go Delete). 없는 key는 오류가 아니다.
    입력이 없거나 형이 틀리거나 모델이 실패하면, init 전이면 오류."""
    key = arg(ctx, specs, "key", str)
    _require_model().delete(key)
