from __future__ import annotations

from toulmin import Context, Specs, arg

from .decode_bounded import _decode_bounded
from .fill_png import _fill_png


def thumbnail(ctx: Context, specs: Specs) -> None:
    """data(그림 바이트: JPEG, PNG, GIF …)를 200x200 PNG(가운데 자르기, Lanczos)로
    만들어 출력 data에 쓴다(Go Thumbnail). 풀 수 없으면 오류, _MAX_PIXELS를 넘으면 413."""
    data = arg(ctx, specs, "data", bytes)
    specs.set(ctx, "data", _fill_png(_decode_bounded(data), 200, 200))
