from __future__ import annotations

import bcrypt
from toulmin import Context, Specs, arg

# Go bcrypt.DefaultCost
_DEFAULT_COST = 10


def hash_password(ctx: Context, specs: Specs) -> None:
    """do: password를 bcrypt(cost 10)로 해시해 hashed-password에 쓴다.
    72바이트 넘는 비밀번호 등 bcrypt 오류는 그대로 올린다."""
    password = arg(ctx, specs, "password", str)
    h = bcrypt.hashpw(password.encode(), bcrypt.gensalt(_DEFAULT_COST))
    specs.set(ctx, "hashed-password", h.decode())
