from __future__ import annotations

from toulmin import Context, Specs, arg, opt_arg

from .kind import Kind
from .set_kind import _set_kind
from .value import Value


def json_status(ctx: Context, specs: Specs) -> None:
    """상태를 밝힌 JSON(Go JSONStatus). 입력: status(int64, 100–599, 필수)와
    body(map[string]any, 선택 — 없거나 None이면 빈 객체)."""
    status = arg(ctx, specs, "status", int)
    if status < 100 or status > 599:
        raise ValueError(f"response: JSONStatus: status {status} is not an HTTP status")
    body = opt_arg(ctx, specs, "body", dict)
    _set_kind(ctx, Value(kind=Kind.JSON, status=status, body=body))
