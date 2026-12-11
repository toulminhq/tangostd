from __future__ import annotations

import io

from PIL import Image, ImageOps


def _fill_png(src: Image.Image, width: int, height: int) -> bytes:
    """src를 width × height로 가운데를 잘라 맞추고(Lanczos) PNG 바이트로 만든다
    (Go imaging.Fill(…, Center, Lanczos) + imaging.Encode(PNG))."""
    out = ImageOps.fit(src, (width, height), Image.Resampling.LANCZOS, centering=(0.5, 0.5))
    buf = io.BytesIO()
    out.save(buf, format="PNG")
    return buf.getvalue()
