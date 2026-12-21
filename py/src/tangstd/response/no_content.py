from __future__ import annotations

from tangine import Context, Specs

from .kind import Kind
from .set_kind import _set_kind
from .value import Value


def no_content(ctx: Context, specs: Specs) -> None:
    """204 No Content로 답한다(Go NoContent). 헤더·쿠키는 지킨다. 입력은 없다."""
    _set_kind(ctx, Value(kind=Kind.NO_CONTENT, status=204))
