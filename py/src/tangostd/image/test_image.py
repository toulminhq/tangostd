import io
import os
import struct
import zlib

import pytest
from PIL import Image
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.errors import ServiceError
from tangostd.image import Funcs, og_image, thumbnail
from tangostd.image.decode_bounded import _MAX_PIXELS, _decode_bounded


def _png_header(width, height):
    """PNG 서명과 width × height 8비트 회색조 IHDR, 빈 IDAT 머리(픽셀 없음): 압축 폭탄의
    머리. (Go 시험은 IHDR만 두지만 Pillow는 IDAT까지 읽어야 그림으로 연다.)"""
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 0, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", b"")


def _png(w, h, mode="RGBA"):
    buf = io.BytesIO()
    Image.new(mode, (w, h)).save(buf, format="PNG")
    return buf.getvalue()


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_decode_bounded():
    bomb = _png_header(100000, 100000)
    for fn in [thumbnail, og_image]:
        with pytest.raises(ServiceError) as ei:
            fn(MapContext(), Specs([InSpec("data", value=bomb), OutSpec("data", ["out"])]))
        assert ei.value.status == 413
    with pytest.raises(ServiceError):
        _decode_bounded(_png_header(_MAX_PIXELS // 1000 + 1, 1000))
    img = _decode_bounded(_png(300, 200, "L"))
    assert img.size[0] == 300
    with pytest.raises(Exception):
        _decode_bounded(b"not an image")


@pytest.mark.parametrize("fn,size", [(thumbnail, (200, 200)), (og_image, (1200, 630))])
def test_resize(fn, size):
    ctx = MapContext()
    fn(ctx, Specs([InSpec("data", value=_png(40, 30)), OutSpec("data", ["out"])]))
    out = Image.open(io.BytesIO(ctx.get("out")))
    assert out.format == "PNG" and out.size == size
    with pytest.raises(ValueError):
        fn(ctx, Specs())
    with pytest.raises(Exception):
        fn(ctx, Specs([InSpec("data", value=b"not an image")]))
