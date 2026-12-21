from __future__ import annotations

from tangine import Context, Specs, arg, opt_arg

from .b_encode import _b_encode
from .send_mail import _send_mail


def send_email(ctx: Context, specs: Specs) -> None:
    """SMTP 서버 host:port로 평문 메일을 PLAIN 인증으로 보내는 do(Go SendEmail).
    입력: host, port(int64), username·password(선택, 없으면 ""), from, to, subject,
    body. 제목은 인쇄 가능한 ASCII가 아니면 RFC 2047 B 인코딩해 CR/LF가 헤더를 더하지
    못한다(from·to의 CR/LF는 오류). 출력은 없고, 입력 오류나 SMTP 실패는 오류다."""
    host = arg(ctx, specs, "host", str)
    port = arg(ctx, specs, "port", int)
    username = opt_arg(ctx, specs, "username", str)
    password = opt_arg(ctx, specs, "password", str)
    sender = arg(ctx, specs, "from", str)
    to = arg(ctx, specs, "to", str)
    subject = arg(ctx, specs, "subject", str)
    body = arg(ctx, specs, "body", str)
    msg = f"From: {sender}\r\nTo: {to}\r\nSubject: {_b_encode(subject)}\r\n\r\n{body}"
    _send_mail(host, port, username, password, sender, to, msg)
