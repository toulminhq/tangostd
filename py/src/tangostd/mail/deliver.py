from __future__ import annotations

import logging
import os

from .b_encode import _b_encode
from .send_mail import _send_mail
from .smtp_config import _SMTPConfig

_log = logging.getLogger(__name__)


def _deliver(cfg: _SMTPConfig, to: str, subject: str, body: str, kind: str) -> None:
    """평문 메일을 보낸다(제목은 UTF-8 B 인코딩, SMTP_USERNAME·SMTP_PASSWORD로 PLAIN
    인증). 실패는 kind와 함께 기록만 하고 돌려주지 않아, 응답으로 주소가 있는지나
    보내기가 됐는지 드러나지 않는다. 본문은 기록하지 않는다."""
    msg = f"From: {cfg.from_}\r\nTo: {to}\r\nSubject: {_b_encode(subject)}\r\n\r\n{body}"
    try:
        _send_mail(cfg.host, cfg.port, os.environ.get("SMTP_USERNAME", ""),
                   os.environ.get("SMTP_PASSWORD", ""), cfg.from_, to, msg)
    except Exception as e:
        _log.error("mail delivery failed", extra={"kind": kind, "error_type": type(e).__name__})
