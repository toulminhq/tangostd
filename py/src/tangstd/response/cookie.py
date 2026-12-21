from __future__ import annotations

from tangine import Context, Specs

from .add_cookie import _add_cookie
from .read_cookie import _read_cookie


def cookie(ctx: Context, specs: Specs) -> None:
    """응답에 Set-Cookie를 더한다(Go Cookie). 앞뒤에 어떤 kind do가 돌아도 남는다.

    입력: name(필수), value, max-age(초; 0·없음 = 세션 쿠키, 음수 = 지움),
    path(기본 "/"), domain(기본 host 한정), secure·http-only(bool, 기본 True),
    same-site("lax" 기본, "strict", "none"; none은 secure가 필요하다).
    """
    _add_cookie(ctx, _read_cookie(ctx, specs))
