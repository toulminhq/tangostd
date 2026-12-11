from __future__ import annotations

import nh3
from toulmin import Context, Specs, arg


def sanitize_html(ctx: Context, specs: Specs) -> None:
    """html을 읽어 위험한 태그·속성을 없앤 sanitized를 쓴다(Go SanitizeHTML;
    bluemonday.UGCPolicy 대신 nh3 기본 허용 목록)."""
    html = arg(ctx, specs, "html", str)
    specs.set(ctx, "sanitized", nh3.clean(html))
