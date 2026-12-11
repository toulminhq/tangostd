from __future__ import annotations

import io

from PIL import Image

from tangostd import errors

# Thumbnail·OgImage가 푸는 가장 큰 그림(가로 × 세로): 40메가픽셀, RGBA로 약 160MB.
# 몇 KB의 PNG·GIF가 100000 × 100000 화면을 밝혀 수십 GB를 잡게 할 수 있다(압축 폭탄).
_MAX_PIXELS = 40_000_000


def _decode_bounded(data: bytes) -> Image.Image:
    """그림 머리만 먼저 읽어(Image.open은 지연 적재) _MAX_PIXELS를 넘으면 픽셀을 풀기
    전에 413 ServiceError를 던지고(Pillow가 먼저 막는 더 큰 그림도 413), 아니면 모두 풀어 RGBA로 돌려준다(Go imaging은
    NRGBA로 푼다). 그림이 아니면 PIL.UnidentifiedImageError."""
    try:
        img = Image.open(io.BytesIO(data))
    except Image.DecompressionBombError as e:
        # Pillow 자체 한도(MAX_IMAGE_PIXELS의 2배)를 넘는 머리는 open이 먼저 막는다.
        raise errors.wrap(413, "payload_too_large", "image too large", e) from e
    w, h = img.size
    px = w * h
    if px > _MAX_PIXELS:
        raise errors.wrap(413, "payload_too_large", "image too large",
                          ValueError(f"image: {w}x{h} is {px} pixels, over {_MAX_PIXELS}"))
    img.load()
    return img.convert("RGBA")
