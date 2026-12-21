from __future__ import annotations

from tangine import Context, Specs, arg, opt_arg

from .is_redirect_status import _is_redirect_status
from .kind import Kind
from .set_kind import _set_kind
from .value import Value


def redirect(ctx: Context, specs: Specs) -> None:
    """location(필수, 비지 않음)으로 리다이렉트한다(Go Redirect). status는 선택:
    301, 302, 303, 307, 308; 기본 302."""
    location = arg(ctx, specs, "location", str)
    if location == "":
        raise ValueError("response: Redirect: location is empty")
    status = opt_arg(ctx, specs, "status", int) or 302
    if not _is_redirect_status(status):
        raise ValueError(f"response: Redirect: status {status} is not 301, 302, 303, 307 or 308")
    _set_kind(ctx, Value(kind=Kind.REDIRECT, status=status, location=location))
