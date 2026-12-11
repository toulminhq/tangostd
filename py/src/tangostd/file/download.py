from __future__ import annotations

from toulmin import Context, Specs, arg

from .require_model import _require_model
from .wrap_not_found import _wrap_not_found


def download(ctx: Context, specs: Specs) -> None:
    """파일 내려받기 do(Go Download, @error 404): init의 FileModel에서 key를 읽어 내용을
    문자열로 출력 "body"에 쓴다. 없는 파일은 저장소 오류를 감싼 404 ServiceError
    (code "not_found"), 그 밖의 입출력 실패는 저장소 오류 그대로. init 전이면 오류.
    바이트는 UTF-8(surrogateescape)로 풀어 Go string처럼 원래 바이트를 잃지 않는다."""
    key = arg(ctx, specs, "key", str)
    model = _require_model()
    try:
        rc = model.download(key)
    except Exception as e:
        w = _wrap_not_found(e)
        if w is e:
            raise
        raise w from e
    try:
        data = rc.read()
    finally:
        rc.close()
    specs.set(ctx, "body", data.decode("utf-8", "surrogateescape"))
