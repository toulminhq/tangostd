from __future__ import annotations

import os

from toulmin import Context, Specs, arg

from tangostd.errors import wrap

from . import _claims


def validate_claims(ctx: Context, specs: Specs) -> None:
    """tokeninfo 클레임을 검사하는 do(Go ValidateClaims).

    입력: tokeninfo(FetchTokeninfo의 dict), client-id-env(OAuth 클라이언트 ID가 든 환경 변수
    이름; 부를 때마다 읽고, 없으면 모든 토큰을 거절). google(sub, 소문자 email,
    display-name dict)을 쓴다. 검사에 실패하면 401 ServiceError, 입력이 없거나 형이
    틀리면 일반 오류.
    """
    info = arg(ctx, specs, "tokeninfo", dict)
    env_name = arg(ctx, specs, "client-id-env", str)
    try:
        identity = _claims.check_claims(info, os.environ.get(env_name, "").strip())
    except Exception as e:  # 거절과 그래프 평가 오류는 401
        raise wrap(401, "", "", e) from e
    specs.set(ctx, "google", identity)
