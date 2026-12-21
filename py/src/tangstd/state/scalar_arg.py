from __future__ import annotations

from tangine import Context, Specs

from .scalar_form import _scalar_form


def _scalar_arg(ctx: Context, specs: Specs | None, name: str) -> str:
    """필수 입력 name을 읽어 _scalar_form 꼴로 돌려준다(Go scalarArg). None 값은 ""(호출자는 ""를
    늘 다르다고 본다). 입력이 없으면 ValueError, 문자열·수가 아니면 TypeError."""
    v, ok = Specs(specs or []).get(ctx, name)
    if not ok:
        raise ValueError(f'state: missing input "{name}"')
    if v is None:
        return ""
    s, ok = _scalar_form(v)
    if not ok:
        raise TypeError(f'state: input "{name}": want string or number, got {type(v).__name__}')
    return s
