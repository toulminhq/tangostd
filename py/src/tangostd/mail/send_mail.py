from __future__ import annotations

import re
import smtplib
import ssl


def _is_localhost(host: str) -> bool:
    return host in ("localhost", "127.0.0.1", "::1")


def _send_mail(host: str, port: int, username: str, password: str, sender: str, to: str, msg: str) -> None:
    """Go smtp.SendMail(addr, smtp.PlainAuth("", username, password, host), …)와 같게
    보낸다: 서버가 STARTTLS를 밝히면 TLS로 올리고(호스트 이름 검증), AUTH PLAIN으로
    인증한다. 서버가 AUTH를 밝히지 않으면 오류, 암호화되지 않은 연결에서는 localhost가
    아니면 PLAIN 인증을 거부한다. from·to의 CR/LF는 오류다. 줄 끝 LF는 CRLF로 바꾼다."""
    for line in (sender, to):
        if "\r" in line or "\n" in line:
            raise ValueError("smtp: A line must not contain CR or LF")
    data = re.sub(rb"(?<!\r)\n", b"\r\n", msg.encode("utf-8", "surrogateescape"))
    with smtplib.SMTP(host, port) as c:
        c.ehlo()
        tls = False
        if c.has_extn("starttls"):
            c.starttls(context=ssl.create_default_context())
            c.ehlo()
            tls = True
        if not c.has_extn("auth"):
            raise smtplib.SMTPNotSupportedError("smtp: server doesn't support AUTH")
        if not tls and not _is_localhost(host):
            raise smtplib.SMTPException("unencrypted connection")
        c.user, c.password = username, password
        c.auth("PLAIN", c.auth_plain, initial_response_ok=True)
        c.sendmail(sender, [to], data)
