from __future__ import annotations

import threading
from dataclasses import dataclass, field
from datetime import timedelta


@dataclass
class Config:
    """런타임 JWT 설정(Go Config). 비밀값이 아닌 환경 변수 이름만 저장하고,
    발급·검증 때마다 os.environ에서 읽는다(재설정 없이 비밀 교체 가능).

    Go의 Mode·CookieAttrs는 gin 쿠키 도우미 전용이라 옮기지 않았다.
    """
    secret_env: str = ""  # 서명 비밀을 담은 환경 변수 이름(예: "JWT_SECRET")
    access_ttl: timedelta = field(default_factory=timedelta)   # IssueToken 수명
    refresh_ttl: timedelta = field(default_factory=timedelta)  # RefreshToken 수명


_cfg_lock = threading.Lock()
_global_cfg = [Config()]


def configure(cfg: Config) -> None:
    """패키지 전역 JWT 설정을 정한다(Go Configure). 나중 호출이 이긴다."""
    with _cfg_lock:
        _global_cfg[0] = cfg


def current_config() -> Config:
    with _cfg_lock:
        return _global_cfg[0]
