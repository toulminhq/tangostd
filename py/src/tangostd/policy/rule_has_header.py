from __future__ import annotations

from typing import Any

from toulmin import Context, Specs, arg, opt_arg

from .specs import HeaderSpec


def has_header(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go HasHeader): headers에 헤더 이름의 값이 비어 있지 않으면 +1, 아니면 -1.
    헤더 이름은 입력 header 또는 HeaderSpec(우선). headers는 선택.
    헤더 이름이 없거나 입력 형이 틀리면 -1과 입력 오류를 근거로 돌려준다."""
    try:
        hs = specs.find("HeaderSpec")
        name = hs.header if isinstance(hs, HeaderSpec) else arg(ctx, specs, "header", str)
        headers = opt_arg(ctx, specs, "headers", dict)
    except (ValueError, TypeError) as e:
        return -1, e
    if not headers.get(name):
        return -1, None
    return 1, None
