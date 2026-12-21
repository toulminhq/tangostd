from __future__ import annotations

import base64
import json
from typing import Any


def _default(o: Any) -> Any:
    if isinstance(o, (bytes, bytearray)):
        return base64.b64encode(o).decode()  # Go []byte → base64 문자열
    raise TypeError(f"json: unsupported type: {type(o).__name__}")


def _marshal_json(v: Any) -> bytes:
    """Go json.Marshal에 맞춘 JSON: 공백 없음, dict 키 정렬, 비ASCII는 UTF-8 그대로,
    <, >, &, U+2028, U+2029는 \\u 이스케이프, bytes는 base64, NaN·Inf는 ValueError,
    직렬화할 수 없는 형은 TypeError."""
    s = json.dumps(v, separators=(",", ":"), sort_keys=True, ensure_ascii=False, allow_nan=False, default=_default)
    for ch, esc in (("<", "\\u003c"), (">", "\\u003e"), ("&", "\\u0026"), (" ", "\\u2028"), (" ", "\\u2029")):
        s = s.replace(ch, esc)
    return s.encode("utf-8", "surrogateescape")
