from __future__ import annotations

from typing import Any

from tangine import Context, InSpec, Specs

from .kind import Kind
from .set_kind import _set_kind
from .value import Value


def json(ctx: Context, specs: Specs) -> None:
    """TANGDOWN 성공 응답 do(Go JSON). 인자 객체 전체가 응답 body다: 입력 이름마다
    body 필드, 그 값(지금 푼 ctx 참조 또는 리터럴)이 필드 값. 없는 ctx 참조는 None.
    Kind.JSON, status 0으로 두고 헤더·쿠키는 지킨다. 출력은 무시한다."""
    body: dict[str, Any] = {}
    for sp in specs:
        if isinstance(sp, InSpec):
            body[sp.name], _ = specs.get(ctx, sp.name)
    _set_kind(ctx, Value(kind=Kind.JSON, body=body))
