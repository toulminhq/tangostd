from __future__ import annotations

from dataclasses import dataclass


@dataclass
class _SMTPConfig:
    """_load_smtp_config가 읽는 SMTP 서버, 보내는 이, 웹 기준 주소.
    사용자 이름과 비밀번호는 보낼 때만 읽는다."""

    host: str = ""
    from_: str = ""
    base: str = ""
    port: int = 0
