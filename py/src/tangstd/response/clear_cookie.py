from __future__ import annotations

from tangine import Context, Specs, arg

from .add_cookie import _add_cookie
from .opt_strings import _opt_strings
from .read_cookie import _new_cookie


def clear_cookie(ctx: Context, specs: Specs) -> None:
    """쿠키 name을 지우는 Set-Cookie를 더한다(Go ClearCookie, Max-Age=0).
    브라우저는 name·path·domain으로 맞추므로 쿠키를 둘 때의 path(기본 "/")와
    domain을 준다. Secure, HttpOnly, SameSite=Lax는 cookie의 기본과 같다."""
    name = arg(ctx, specs, "name", str)
    if name == "":
        raise ValueError("response: ClearCookie: name is empty")
    s = _opt_strings(ctx, specs, "path", "domain")
    _add_cookie(ctx, _new_cookie(name, "", s["path"] or "/", s["domain"], -1, True, True, "Lax"))
