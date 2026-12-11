"""tokeninfo 호출 도우미(Go consts.go, init.go, current_client.go, base_url.go,
allowed_tokeninfo_url.go, is_jwt_shape.go, is_base64url_part.go, tokeninfo.go, get_tokeninfo.go)."""
from __future__ import annotations

import ipaddress
import json
import os
import threading
import urllib.request
from dataclasses import dataclass
from typing import Any
from urllib.parse import SplitResult, urlsplit

# DEFAULT_BASE_URL은 Google tokeninfo 호스트. MAX_TOKEN_LEN은 요청 전에 받는 ID 토큰 길이 상한,
# MAX_BODY_LEN은 읽는 답 본문 상한, REQUEST_TIMEOUT은 호출 한 번의 시간 상한(초).
DEFAULT_BASE_URL = "https://oauth2.googleapis.com"
MAX_TOKEN_LEN = 4096
MAX_BODY_LEN = 1 << 20
REQUEST_TIMEOUT = 5.0

_client_lock = threading.Lock()
_opener: Any = None
_default_opener = urllib.request.build_opener()


def init(opener: Any) -> None:
    """FetchTokeninfo가 쓸 HTTP 클라이언트를 정한다(Go Init(*http.Client)).

    opener는 urllib.request.OpenerDirector처럼 open(request, timeout=...)이 있는 것.
    None(기본)이면 urllib.request.build_opener()의 기본 opener. 시험은 프로세스 안에서
    답하는 handler를 넣은 opener를 주입해 네트워크를 쓰지 않는다.
    """
    global _opener
    with _client_lock:
        _opener = opener


def current_client() -> Any:
    """주입된 opener, 없으면 기본 opener."""
    with _client_lock:
        return _default_opener if _opener is None else _opener


def base_url(env_name: str) -> str:
    """os.environ[env_name](앞뒤 공백·끝 "/" 제거)을 tokeninfo 주소로 쓴다.
    env_name이 비었거나 변수가 없으면 DEFAULT_BASE_URL."""
    if env_name == "":
        return DEFAULT_BASE_URL
    base = os.environ.get(env_name, "").strip().rstrip("/")
    return base or DEFAULT_BASE_URL


def allowed_tokeninfo_url(u: SplitResult) -> bool:
    """https 주소이거나 루프백 호스트(localhost, 127.0.0.0/8, ::1)의 http 주소만 허용한다."""
    if u.scheme == "https":
        return True
    if u.scheme != "http":
        return False
    host = u.hostname or ""
    if host == "localhost":
        return True
    try:
        return ipaddress.ip_address(host).is_loopback
    except ValueError:
        return False


def is_base64url_part(part: str) -> bool:
    """part가 비지 않고 base64url 문자만 있는지."""
    if part == "":
        return False
    return all(("A" <= r <= "Z") or ("a" <= r <= "z") or ("0" <= r <= "9") or r in "-_" for r in part)


def is_jwt_shape(token: str) -> bool:
    """token이 1..4096바이트이고 점으로 나뉜 base64url 세 덩어리인지."""
    n = len(token.encode())
    if n == 0 or n > MAX_TOKEN_LEN or token.count(".") != 2:
        return False
    return all(is_base64url_part(p) for p in token.split("."))


@dataclass
class Tokeninfo:
    """tokeninfo 엔드포인트가 돌려주는 JSON 본문. 모든 클레임이 문자열이다."""
    iss: str = ""
    aud: str = ""
    sub: str = ""
    email: str = ""
    email_verified: str = ""
    exp: str = ""
    name: str = ""


_FIELDS = ("iss", "aud", "sub", "email", "email_verified", "exp", "name")


def _decode(body: bytes) -> Tokeninfo:
    try:
        v = json.loads(body)
    except ValueError as e:
        raise ValueError(f"google tokeninfo: decode: {e}") from e
    if v is None:
        return Tokeninfo()
    if not isinstance(v, dict):
        raise ValueError(f"google tokeninfo: decode: want object, got {type(v).__name__}")
    info = Tokeninfo()
    for k in _FIELDS:
        if k not in v or v[k] is None:
            continue
        if not isinstance(v[k], str):
            raise ValueError(f"google tokeninfo: decode: {k} is not a string")
        setattr(info, k, v[k])
    return info


def get_tokeninfo(base: str, token: str) -> Tokeninfo:
    """Google(base)에 token의 서명·만료 확인을 맡긴다. token은 이미 JWT 모양이라 그대로
    쿼리에 넣는다. 허용되지 않는 base, 전송 오류, 200이 아닌 상태, MAX_BODY_LEN 안에서
    풀리지 않는 본문은 오류다."""
    url = base + "/tokeninfo?id_token=" + token
    u = urlsplit(url)  # 잘못된 주소면 ValueError
    if not allowed_tokeninfo_url(u):
        raise ValueError(f"google tokeninfo: base {base!r} is neither https nor a loopback http address")
    req = urllib.request.Request(url, method="GET")
    with current_client().open(req, timeout=REQUEST_TIMEOUT) as resp:
        status = resp.status if hasattr(resp, "status") else resp.getcode()
        if status != 200:
            raise ValueError(f"google tokeninfo: status {status}")
        body = resp.read(MAX_BODY_LEN)
    return _decode(body)
