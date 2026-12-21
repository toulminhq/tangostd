from __future__ import annotations

from typing import Any

from tangine import Context, Specs, arg


def _list_arg(ctx: Context, specs: Specs, name: str, elem: type) -> list[Any]:
    """필수 입력 name을 elem 원소의 list로 읽는다(Go Arg[[]T]). 원소 형이 틀리면 TypeError."""
    v = arg(ctx, specs, name, list)
    for x in v:
        if not isinstance(x, elem):
            raise TypeError(f'price: input "{name}": want list of {elem.__name__}, got element {type(x).__name__}')
    return v
