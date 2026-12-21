from __future__ import annotations

from tangine import Context, Specs, arg

from .require_model import _require_model


def delete(ctx: Context, specs: Specs) -> None:
    """파일 삭제 do(Go Delete): init의 FileModel에서 key를 지운다. 이미 없는 파일은
    성공이다. 입력이 없거나 다른 저장소 실패는 오류. init 전이면 오류."""
    key = arg(ctx, specs, "key", str)
    _require_model().delete(key)
