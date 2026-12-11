from __future__ import annotations

import io

from toulmin import Context, Specs, arg

from .require_model import _require_model


def upload(ctx: Context, specs: Specs) -> None:
    """파일 올리기 do(Go Upload): body를 init의 FileModel에 key로 두고 key를 출력 "key"에
    쓴다. 입력이 없거나 저장이 실패하면 오류. init 전이면 오류."""
    key = arg(ctx, specs, "key", str)
    body = arg(ctx, specs, "body", str)
    model = _require_model()
    model.upload(key, io.BytesIO(body.encode("utf-8", "surrogateescape")))
    specs.set(ctx, "key", key)
