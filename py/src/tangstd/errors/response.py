from __future__ import annotations

from tangine import Context, Specs, arg

from .new import new


def response(ctx: Context, specs: Specs) -> None:
    """TANGDOWN 거절 do(Go Response). 늘 ServiceError(status=code, message)를 던져
    흐름을 멈춘다. 입력이 없거나 형이 틀리면 그 입력 오류를 그대로 던진다."""
    code = arg(ctx, specs, "code", int)
    message = arg(ctx, specs, "message", str)
    raise new(code, "", message)
