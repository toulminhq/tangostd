from __future__ import annotations

import os
import queue
import socket
import threading

import pytest
from toulmin import InSpec, MapContext, OutSpec, Specs

from .b_encode import _b_encode
from .deliver import _deliver
from .funcs import Funcs
from .load_smtp_config import _load_smtp_config
from .mail_options import _mail_options
from .render_body import _render_body
from .send_account_mail import send_account_mail
from .send_email import send_email
from .send_security_notice import send_security_notice
from .send_template_email import send_template_email
from .smtp_config import _SMTPConfig


def _in(name, v):
    return InSpec(name, value=v)


def _serve_fake_smtp():
    """Go serveFakeSMTP: 127.0.0.1에서 SMTP 세션 하나를 받고(AUTH PLAIN만 밝혀 STARTTLS
    없음) 명령마다 성공으로 답하며, QUIT 때 받은 DATA 줄들을 큐로 보낸다."""
    ln = socket.socket()
    ln.bind(("127.0.0.1", 0))
    ln.listen(1)
    ln.settimeout(10)
    got: queue.Queue[str] = queue.Queue(1)

    def run():
        try:
            conn, _ = ln.accept()
        except OSError:
            return
        with conn, conn.makefile("rb") as r:
            data = []
            conn.sendall(b"220 fake\r\n")
            for raw in r:
                line = raw.decode("utf-8", "surrogateescape").rstrip("\r\n")
                cmd = line.split(" ", 1)[0].upper()
                if cmd == "QUIT":
                    conn.sendall(b"221 bye\r\n")
                    got.put("".join(data))
                    return
                if cmd == "EHLO":
                    conn.sendall(b"250-fake\r\n250 AUTH PLAIN\r\n")
                elif cmd == "AUTH":
                    conn.sendall(b"235 ok\r\n")
                elif cmd == "DATA":
                    conn.sendall(b"354 go\r\n")
                elif line == "." or cmd in ("MAIL", "RCPT"):
                    conn.sendall(b"250 ok\r\n")
                else:
                    data.append(line + "\n")
        ln.close()

    threading.Thread(target=run, daemon=True).start()
    return "127.0.0.1", ln.getsockname()[1], got


def _closed_port() -> int:
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    return port


@pytest.fixture(autouse=True)
def _env(monkeypatch):
    for k in ("SMTP_HOST", "SMTP_PORT", "SMTP_USERNAME", "SMTP_PASSWORD", "SMTP_FROM", "MAIL_FROM", "APP_BASE_URL"):
        monkeypatch.delenv(k, raising=False)
    return monkeypatch


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_b_encode():
    assert _b_encode("Hi") == "Hi"
    assert _b_encode("안녕") == "=?utf-8?b?7JWI64WV?="
    long = _b_encode("가" * 30)
    assert all(len(w) <= 75 for w in long.split(" ")) and len(long.split(" ")) > 1


def test_deliver(_env):
    _env.setenv("SMTP_USERNAME", "u")
    _env.setenv("SMTP_PASSWORD", "p")
    host, port, got = _serve_fake_smtp()
    _deliver(_SMTPConfig(host=host, port=port, from_="a@x.test"), "b@x.test", "안녕", "plain body", "test")
    msg = got.get(timeout=10)
    for want in ("From: a@x.test", "To: b@x.test", "Subject: " + _b_encode("안녕"), "plain body"):
        assert want in msg
    _deliver(_SMTPConfig(host="127.0.0.1", port=_closed_port(), from_="a@x.test"), "b@x.test", "Hi", "body", "test")


def test_header_injection(_env):
    evil = "Hi\r\nBcc: victim@evil.test"
    host, port, got = _serve_fake_smtp()
    base = [_in("host", host), _in("port", port), _in("from", "a@x.test"), _in("body", "b")]
    send_email(MapContext(), Specs(base + [_in("to", "b@x.test"), _in("subject", evil)]))
    msg = got.get(timeout=10)
    assert "\nBcc:" not in msg and not msg.startswith("Bcc:") and "Subject: =?utf-8?b?" in msg
    with pytest.raises(Exception):
        send_email(MapContext(), Specs(base + [_in("to", "b@x.test\r\nBcc: victim@evil.test"), _in("subject", "Hi")]))

    host, port, got = _serve_fake_smtp()
    _env.setenv("SMTP_HOST", host)
    _env.setenv("SMTP_PORT", str(port))
    _env.setenv("SMTP_FROM", "a@x.test")
    specs = Specs([_in("to", "b@x.test"), _in("subject", evil), _in("template-name", "<p>{{ name }}</p>"),
                   _in("data", {"name": '<a href="https://evil.test">click</a>'})])
    send_template_email(MapContext(), specs)
    msg = got.get(timeout=10)
    assert "\nBcc:" not in msg and "<a href=" not in msg and "&lt;a href=" in msg


def test_load_smtp_config(_env):
    _env.setenv("SMTP_HOST", "")
    _env.setenv("SMTP_PORT", "-1")
    _env.setenv("MAIL_FROM", "")
    _env.setenv("APP_BASE_URL", "")
    cfg, ok = _load_smtp_config("d@x.test", "http://default.test/")
    assert not ok and cfg.port == 587 and cfg.from_ == "d@x.test" and cfg.base == "http://default.test"
    _env.setenv("SMTP_HOST", " smtp.test ")
    _env.setenv("SMTP_PORT", "2525")
    _env.setenv("MAIL_FROM", "m@x.test")
    _env.setenv("APP_BASE_URL", "https://app.test//")
    cfg, ok = _load_smtp_config("d@x.test", "http://default.test")
    assert ok and cfg.host == "smtp.test" and cfg.port == 2525 and cfg.from_ == "m@x.test" and cfg.base == "https://app.test"


@pytest.mark.parametrize("specs,want,err", [
    ([_in("kind", 1)], None, True),
    ([_in("default-from", 1)], None, True),
    ([_in("default-base-url", 1)], None, True),
    ([], ("", "", ""), False),
    ([_in("kind", "reset"), _in("default-from", "a@x.test"), _in("default-base-url", "https://x.test")],
     ("reset", "a@x.test", "https://x.test"), False),
])
def test_mail_options(specs, want, err):
    if err:
        with pytest.raises(TypeError):
            _mail_options(MapContext(), Specs(specs), "kind")
    else:
        assert _mail_options(MapContext(), Specs(specs), "kind") == want


@pytest.mark.parametrize("src,data,want", [
    ("{{ name", None, None),
    ("{{ name.first }}", {"name": 1}, None),
    ("Hi {{ name }}", {"name": "Kim"}, "Hi Kim"),
])
def test_render_body(src, data, want):
    if want is None:
        with pytest.raises(Exception):
            _render_body(src, data)
    else:
        assert _render_body(src, data) == want


_REQUIRED_ACCOUNT = [_in("subject", "s"), _in("link-path", "/p"), _in("body", "b")]


def test_send_account_mail_errors(_env):
    _env.setenv("SMTP_HOST", "")
    ctx = MapContext()
    for i in range(len(_REQUIRED_ACCOUNT)):
        with pytest.raises(ValueError):
            send_account_mail(ctx, Specs(_REQUIRED_ACCOUNT[:i] + _REQUIRED_ACCOUNT[i + 1:]))
    for name in ("to", "token", "purpose", "default-from", "default-base-url"):
        with pytest.raises(TypeError):
            send_account_mail(ctx, Specs([_in(name, 1)] + _REQUIRED_ACCOUNT))
    for src in ("{{", "{% include 'missing' %}"):
        with pytest.raises(Exception):
            send_account_mail(ctx, Specs(_REQUIRED_ACCOUNT[:2] + [_in("body", src)]))


def test_send_account_mail(_env):
    host, port, got = _serve_fake_smtp()
    _env.setenv("SMTP_HOST", host)
    _env.setenv("SMTP_PORT", str(port))
    _env.setenv("MAIL_FROM", "")
    _env.setenv("APP_BASE_URL", "http://web.test/")
    base = [_in("subject", "[앱] 비밀번호 재설정"), _in("link-path", "/reset-password"),
            _in("body", "열어 주세요.\r\n\r\n{{ link }}\r\n\r\ntoken: {{ token }}\r\n"),
            _in("purpose", "password_reset"), _in("default-from", "no-reply@x.test"),
            _in("default-base-url", "http://localhost:5173"), OutSpec("accepted", ["sent"])]

    def send(to, token):
        ctx = MapContext()
        send_account_mail(ctx, Specs([_in("to", to), _in("token", token)] + base))
        return ctx.get("sent") is True

    assert send("a@x.test", "a+b")
    msg = got.get(timeout=10)
    for want in ("From: no-reply@x.test", "To: a@x.test", "Subject: =?utf-8?b?",
                 "http://web.test/reset-password?token=a%2Bb", "token: a+b"):
        assert want in msg
    _env.setenv("SMTP_PORT", str(_closed_port()))
    assert send("", "t") and send("a@x.test", "")
    assert send("a@x.test", "t")  # 보내기 실패는 응답을 바꾸지 않는다
    _env.setenv("SMTP_HOST", "")
    assert send("a@x.test", "t")


def test_send_email():
    host, port, got = _serve_fake_smtp()
    ctx = MapContext()
    all_ = [_in("host", host), _in("port", port), _in("username", "u"), _in("password", "p"),
            _in("from", "a@x.test"), _in("to", "b@x.test"), _in("subject", "Hi"), _in("body", "plain body")]
    send_email(ctx, Specs(all_))
    msg = got.get(timeout=10)
    assert "Subject: Hi" in msg and "plain body" in msg
    for i in range(len(all_)):
        with pytest.raises(TypeError):
            send_email(ctx, Specs(all_[:i] + all_[i + 1:] + [_in(all_[i].name, 1.5)]))
    all_[1] = _in("port", _closed_port())
    with pytest.raises(OSError):
        send_email(ctx, Specs(all_))


def test_send_security_notice(_env):
    host, port, got = _serve_fake_smtp()
    _env.setenv("SMTP_HOST", host)
    _env.setenv("SMTP_PORT", str(port))
    _env.setenv("MAIL_FROM", "sec@x.test")
    _env.setenv("APP_BASE_URL", "")
    required = [_in("subject", "바뀜"), _in("body", "이메일이 {{ detail }}(으)로 바뀌었습니다.\r\n보안 활동: {{ base }}/me/activity\r\n")]
    opts = [_in("detail", "n@x.test"), _in("kind", "email_changed"), _in("default-base-url", "http://localhost:5173")]
    ctx = MapContext()
    all_ = [_in("to", "old@x.test")] + required + opts
    send_security_notice(ctx, Specs(all_))
    msg = got.get(timeout=10)
    for want in ("From: sec@x.test", "To: old@x.test", "n@x.test(으)로", "http://localhost:5173/me/activity"):
        assert want in msg
    _env.setenv("SMTP_PORT", str(_closed_port()))
    send_security_notice(ctx, Specs([_in("to", "")] + required))
    send_security_notice(ctx, Specs(all_))  # 보내기 실패는 오류가 아니다
    _env.setenv("SMTP_HOST", "")
    send_security_notice(ctx, Specs(all_))
    for i in range(len(required)):
        with pytest.raises(ValueError):
            send_security_notice(ctx, Specs(required[:i] + required[i + 1:]))
    for name in ("to", "detail", "kind"):
        with pytest.raises(TypeError):
            send_security_notice(ctx, Specs([_in(name, 1)] + required))
    with pytest.raises(Exception):
        send_security_notice(ctx, Specs([required[0], _in("body", "{{")]))


def test_send_template_email(_env):
    host, port, got = _serve_fake_smtp()
    _env.setenv("SMTP_HOST", host)
    _env.setenv("SMTP_PORT", str(port))
    _env.setenv("SMTP_FROM", "a@x.test")
    ctx = MapContext()
    all_ = [_in("to", "b@x.test"), _in("subject", "Hi"), _in("template-name", "<h1>Hello</h1>")]
    with_data = [all_[0], all_[1], _in("template-name", "<h1>Hello {{ name }}</h1>"), _in("data", {"name": "Kim"})]
    send_template_email(ctx, Specs(with_data))
    msg = got.get(timeout=10)
    assert "text/html" in msg and "<h1>Hello Kim</h1>" in msg
    for i in range(len(all_)):
        with pytest.raises(ValueError):
            send_template_email(ctx, Specs(all_[:i] + all_[i + 1:]))
    for src in ("{{", "{% include 'missing' %}"):
        with pytest.raises(Exception):
            send_template_email(ctx, Specs([all_[0], all_[1], _in("template-name", src)]))
    _env.setenv("SMTP_PORT", str(_closed_port()))
    with pytest.raises(OSError):
        send_template_email(ctx, Specs(all_))
