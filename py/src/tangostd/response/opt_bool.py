from __future__ import annotations

from toulmin import Context, Specs, opt_arg


def _opt_bool(ctx: Context, specs: Specs, name: str, default: bool) -> bool:
    """bool 입력 name. 입력(또는 ctx 경로)이 없으면 default, None이면 False,
    다른 형이면 오류."""
    _, ok = specs.get(ctx, name)
    if not ok:
        return default
    return opt_arg(ctx, specs, name, bool)
