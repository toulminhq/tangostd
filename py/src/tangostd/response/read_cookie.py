from __future__ import annotations

from http.cookies import Morsel

from toulmin import Context, Specs, arg, opt_arg

from .opt_bool import _opt_bool
from .opt_strings import _opt_strings
from .parse_same_site import _parse_same_site


def _new_cookie(name: str, value: str, path: str, domain: str, max_age: int,
                secure: bool, http_only: bool, same_site: str) -> Morsel:
    """Go http.Cookie 필드로 Morsel을 만든다. max_age는 Go MaxAge처럼
    0 = 속성 없음(세션 쿠키), 음수 = 지움(Max-Age=0), 양수 = 그 초."""
    c: Morsel = Morsel()
    c.set(name, value, value)
    c["path"] = path
    if domain:
        c["domain"] = domain
    if max_age > 0:
        c["max-age"] = str(max_age)
    elif max_age < 0:
        c["max-age"] = "0"
    c["secure"] = secure
    c["httponly"] = http_only
    c["samesite"] = same_site
    return c


def _read_cookie(ctx: Context, specs: Specs) -> Morsel:
    """name(필수, 비지 않음), value, path(기본 "/"), domain, max-age, secure와
    http-only(기본 True), same-site(기본 lax)를 읽는다. SameSite=None은 secure가 필요하다."""
    name = arg(ctx, specs, "name", str)
    if name == "":
        raise ValueError("response: Cookie: name is empty")
    s = _opt_strings(ctx, specs, "value", "path", "domain", "same-site")
    max_age = opt_arg(ctx, specs, "max-age", int)
    secure = _opt_bool(ctx, specs, "secure", True)
    http_only = _opt_bool(ctx, specs, "http-only", True)
    same_site = _parse_same_site(s["same-site"])
    if same_site == "None" and not secure:
        raise ValueError("response: Cookie: same-site none needs secure")
    return _new_cookie(name, s["value"], s["path"] or "/", s["domain"], max_age, secure, http_only, same_site)
