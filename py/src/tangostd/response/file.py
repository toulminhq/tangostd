from __future__ import annotations

from toulmin import Context, Specs

from .kind import Kind
from .read_file_data import _read_file_data
from .set_kind import _set_kind
from .value import Value


def file(ctx: Context, specs: Specs) -> None:
    """파일로 답한다(Go File; Kind.FILE, status 0 = OpenAPI 성공 상태).

    입력(모두 선택 문자열): path(host가 내주는 로컬 파일) 또는 content(바이트,
    예: file.download의 body) — 하나만; filename, content-type, disposition.
    """
    _set_kind(ctx, Value(kind=Kind.FILE, file=_read_file_data(ctx, specs)))
