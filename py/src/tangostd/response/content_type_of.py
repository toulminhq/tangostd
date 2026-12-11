from __future__ import annotations

import mimetypes
import os


def _content_type_of(name: str) -> str:
    """name 확장자에 등록된 미디어 형(Go mime.TypeByExtension: 그대로, 없으면 소문자로).
    없으면 application/octet-stream."""
    ext = os.path.splitext(name)[1]
    if not ext:
        return "application/octet-stream"
    mimetypes.init()
    return mimetypes.types_map.get(ext) or mimetypes.types_map.get(ext.lower()) or "application/octet-stream"
