from __future__ import annotations

import os

from .smtp_config import _SMTPConfig


def _load_smtp_config(default_from: str, default_base: str) -> tuple[_SMTPConfig, bool]:
    """SMTP_HOST, SMTP_PORT(없거나 틀리거나 양수가 아니면 587), MAIL_FROM(없으면
    default_from), APP_BASE_URL(끝 "/"를 떼고, 없으면 default_base)을 읽는다.
    SMTP_HOST가 비면 ok는 False(보내기 꺼짐, 개발 기본)지만 base는 채운다."""
    cfg = _SMTPConfig(host=os.environ.get("SMTP_HOST", "").strip(), port=587)
    try:
        p = int(os.environ.get("SMTP_PORT", "").strip())
        if p > 0:
            cfg.port = p
    except ValueError:
        pass
    cfg.from_ = os.environ.get("MAIL_FROM", "").strip() or default_from
    cfg.base = os.environ.get("APP_BASE_URL", "").strip().rstrip("/") or default_base.rstrip("/")
    return cfg, cfg.host != ""
