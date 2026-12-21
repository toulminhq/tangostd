from __future__ import annotations

import os

from tangine import Context, Specs, arg

from .b_encode import _b_encode
from .render_body import _render
from .send_mail import _send_mail


def send_template_email(ctx: Context, specs: Specs) -> None:
    """template-name을 HTML 틀(Jinja2, 자동 이스케이프)로 선택 입력 data(없으면 None)를
    넣어 펼치고 HTML 메일로 보내는 do(Go SendTemplateEmail). SMTP 서버는 환경 변수
    (SMTP_HOST, SMTP_PORT, SMTP_USERNAME, SMTP_PASSWORD, SMTP_FROM)에서 읽는다.
    출력은 없고, 필수 입력 오류·틀 오류·SMTP 실패는 오류다."""
    to = arg(ctx, specs, "to", str)
    subject = arg(ctx, specs, "subject", str)
    template_name = arg(ctx, specs, "template-name", str)
    data, _ = Specs.get(specs, ctx, "data")  # 선택; 없으면 None, 아무 형이나 받는다
    host = os.environ.get("SMTP_HOST", "")
    try:
        port = int(os.environ.get("SMTP_PORT", ""))
    except ValueError:
        port = 0
    sender = os.environ.get("SMTP_FROM", "")
    body = _render(template_name, data, True)
    msg = (f"From: {sender}\r\nTo: {to}\r\nSubject: {_b_encode(subject)}\r\nMIME-Version: 1.0\r\n"
           f"Content-Type: text/html; charset=\"UTF-8\"\r\n\r\n{body}")
    _send_mail(host, port, os.environ.get("SMTP_USERNAME", ""), os.environ.get("SMTP_PASSWORD", ""),
               sender, to, msg)
