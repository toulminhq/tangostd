from __future__ import annotations

from typing import Any

import bcrypt
from tangine import Context, Specs, arg, opt_arg

from ._helpers import ERR_MISMATCHED
from .dummy_hash import DUMMY_HASH
from .errors import ERR_NO_PASSWORD_HASH


def verify_password(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule: password가 password-hash와 맞으면 +1, 아니면 -1.
    password-hash가 없거나 비면 DUMMY_HASH와 비교해 같은 시간을 쓰고
    -1, ERR_NO_PASSWORD_HASH. 그 밖의 -1 증거는 bcrypt 오류나 입력 오류."""
    try:
        h = opt_arg(ctx, specs, "password-hash", str)
        password = arg(ctx, specs, "password", str)
    except (TypeError, ValueError) as e:
        return -1.0, e
    if h == "":
        try:
            bcrypt.checkpw(password.encode(), DUMMY_HASH.encode())
        except ValueError:
            pass
        return -1.0, ERR_NO_PASSWORD_HASH
    try:
        ok = bcrypt.checkpw(password.encode(), h.encode())
    except ValueError as e:
        return -1.0, e
    if not ok:
        return -1.0, ERR_MISMATCHED
    return 1.0, None
