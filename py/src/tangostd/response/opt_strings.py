from __future__ import annotations

from toulmin import Context, Specs, opt_arg


def _opt_strings(ctx: Context, specs: Specs, *names: str) -> dict[str, str]:
    """선택 문자열 입력을 이름마다 읽는다. 처음 만난 다른 형의 입력이 오류다."""
    return {name: opt_arg(ctx, specs, name, str) for name in names}
