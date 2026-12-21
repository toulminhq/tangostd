from __future__ import annotations

import dataclasses
import re

from tangine import Context, Specs, arg

from .ctx_key import CTX_KEY
from .from_ctx import from_ctx

_TOKEN = re.compile(r"^[!#$%&'*+\-.^_`|~0-9A-Za-z]+$")


def _canonical_header_key(name: str) -> str:
    """Go textproto.CanonicalMIMEHeaderKey: "x-a" → "X-A". 토큰이 아니면 그대로."""
    if not _TOKEN.match(name):
        return name
    return "-".join(p[:1].upper() + p[1:].lower() for p in name.split("-"))


def header(ctx: Context, specs: Specs) -> None:
    """응답 헤더 하나를 더한다(Go Header; name·value 모두 필수 문자열, name은 비지
    않음). 값은 쌓이며(http.Header.Add) 앞뒤의 어떤 kind do를 지나도 남는다."""
    name = arg(ctx, specs, "name", str)
    if name == "":
        raise ValueError("response: Header: name is empty")
    value = arg(ctx, specs, "value", str)
    cur, _ = from_ctx(ctx)
    h = {k: list(v) for k, v in (cur.headers or {}).items()}
    h.setdefault(_canonical_header_key(name), []).append(value)
    ctx.set(CTX_KEY, dataclasses.replace(cur, headers=h))
