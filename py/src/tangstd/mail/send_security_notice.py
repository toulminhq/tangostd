from __future__ import annotations

import logging

from tangine import Context, Specs, arg, opt_arg

from .deliver import _deliver
from .load_smtp_config import _load_smtp_config
from .mail_options import _mail_options
from .render_body import _render_body

_log = logging.getLogger(__name__)


def send_security_notice(ctx: Context, specs: Specs) -> None:
    """토큰 없는 보안 알림 do(Go SendSecurityNotice, 예: 옛 주소로 "이메일이 바뀌었다").
    입력: to(선택; 비면 보내지 않는다), subject, body(평문 틀; base = APP_BASE_URL,
    detail), 선택 detail, kind(기록 이름표), default-from, default-base-url. 출력은
    없고 보내기 실패는 기록만 한다. 필수 입력 오류·틀 오류는 오류."""
    to = opt_arg(ctx, specs, "to", str)
    subject = arg(ctx, specs, "subject", str)
    src = arg(ctx, specs, "body", str)
    detail = opt_arg(ctx, specs, "detail", str)
    kind, default_from, default_base = _mail_options(ctx, specs, "kind")
    cfg, ok = _load_smtp_config(default_from, default_base)
    body = _render_body(src, {"base": cfg.base, "detail": detail})
    if to == "":
        return
    if not ok:
        _log.info("mail delivery disabled: SMTP_HOST is not set", extra={"kind": kind})
        return
    _deliver(cfg, to, subject, body, kind)
