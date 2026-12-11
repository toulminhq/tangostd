from __future__ import annotations

import logging
from urllib.parse import quote_plus

from toulmin import Context, Specs, arg, opt_arg

from .deliver import _deliver
from .load_smtp_config import _load_smtp_config
from .mail_options import _mail_options
from .render_body import _render_body

_log = logging.getLogger(__name__)


def send_account_mail(ctx: Context, specs: Specs) -> None:
    """계정 토큰 메일 do(Go SendAccountMail). 입력: to와 token(선택; 하나라도 비면
    보내지 않는다 — 예: 가입하지 않은 주소, 응답은 같다), subject, link-path(토큰 링크가
    여는 웹 경로), body(평문 틀; link = APP_BASE_URL + link-path + "?token=" + 이스케이프한
    token, 그리고 token), 선택 purpose(기록 이름표), default-from, default-base-url.
    늘 accepted = True를 쓴다: 보내기 실패는 기록만 한다. 필수 입력 오류·틀 오류는 오류."""
    to = opt_arg(ctx, specs, "to", str)
    token = opt_arg(ctx, specs, "token", str)
    subject = arg(ctx, specs, "subject", str)
    link_path = arg(ctx, specs, "link-path", str)
    src = arg(ctx, specs, "body", str)
    purpose, default_from, default_base = _mail_options(ctx, specs, "purpose")
    cfg, ok = _load_smtp_config(default_from, default_base)
    link = cfg.base + link_path + "?token=" + quote_plus(token)
    body = _render_body(src, {"link": link, "token": token})
    if to == "" or token == "":
        specs.set(ctx, "accepted", True)
        return
    if not ok:
        _log.info("mail delivery disabled: SMTP_HOST is not set", extra={"purpose": purpose})
        specs.set(ctx, "accepted", True)
        return
    _deliver(cfg, to, subject, body, purpose)
    specs.set(ctx, "accepted", True)
