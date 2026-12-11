from __future__ import annotations

from toulmin import Context, Specs, arg, opt_arg

from tangostd.errors import wrap

from . import _http


def fetch_tokeninfo(ctx: Context, specs: Specs) -> None:
    """Google ID 토큰을 tokeninfo로 확인하는 do(Go FetchTokeninfo).

    입력: id-token, 선택 base-url-env(https://oauth2.googleapis.com을 바꿀 환경 변수 이름;
    https이거나 루프백 http만). JWT 모양이 아니면 부르지 않는다. tokeninfo(iss, aud, sub,
    email, email-verified, exp, name 문자열 dict, 검사 전)를 쓴다. 모양이 틀리거나 조회가
    실패하면 401 ServiceError, 입력이 없거나 형이 틀리면 일반 오류. init의 클라이언트와
    5초 제한을 쓴다.
    """
    token = arg(ctx, specs, "id-token", str)
    env_name = opt_arg(ctx, specs, "base-url-env", str)
    if not _http.is_jwt_shape(token):
        raise wrap(401, "", "", ValueError("google id token: malformed"))
    try:
        info = _http.get_tokeninfo(_http.base_url(env_name), token)
    except Exception as e:  # 전송·상태·본문 오류는 모두 401
        raise wrap(401, "", "", e) from e
    specs.set(ctx, "tokeninfo", {
        "iss": info.iss,
        "aud": info.aud,
        "sub": info.sub,
        "email": info.email,
        "email-verified": info.email_verified,
        "exp": info.exp,
        "name": info.name,
    })
