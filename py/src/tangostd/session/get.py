from __future__ import annotations

from toulmin import Context, Specs, arg

from tangostd.errors import new

from .require_model import _require_model


def get(ctx: Context, specs: Specs) -> None:
    """패키지 모델에서 key를 읽어 저장된 문자열을 출력 value에 쓰는 do(Go Get).
    없거나 만료된 key는 404 ServiceError(code "not_found")이며 아무것도 쓰지 않는다.
    입력이 없거나 형이 틀리면, 저장된 값이 문자열이 아니면, 모델이 실패하면, init
    전이면 오류."""
    key = arg(ctx, specs, "key", str)
    found, value = _require_model().get(key)
    if not found:
        raise new(404, "not_found", "session not found")
    if not isinstance(value, str):
        raise TypeError(f"session: stored value for {key!r} is not a string, got {type(value).__name__}")
    specs.set(ctx, "value", value)
