use std::collections::HashMap;
use std::env;
use std::io::{BufRead, BufReader, Write};
use std::net::TcpListener;
use std::rc::Rc;
use std::sync::mpsc::{self, Receiver};
use std::sync::{Mutex, MutexGuard};
use std::thread;

use serde_json::{json, Value};
use toulmin::{MapContext, Spec};

use super::b_encode::b_encode;
use super::deliver::deliver;
use super::load_smtp_config::load_smtp_config;
use super::mail_options::mail_options;
use super::query_escape::query_escape;
use super::render_body::render_body;
use super::smtp_config::SmtpConfig;
use super::*;
use crate::internal::testutil::{get, lit, out};
use crate::internal::AnyMap;

/// 프로세스 환경 변수를 바꾸는 시험을 차례로 돌린다(Go `t.Setenv`).
static ENV: Mutex<()> = Mutex::new(());

fn lock() -> MutexGuard<'static, ()> {
    ENV.lock().unwrap_or_else(|e| e.into_inner())
}

/// 127.0.0.1에서 SMTP 세션 하나를 받는 가짜 서버(Go `serveFakeSMTP`). AUTH PLAIN만 알리고
/// (STARTTLS 없음) 모든 명령에 성공으로 답하며, 클라이언트가 QUIT하면 받은 DATA 줄들을
/// 돌려준 채널로 보낸다.
fn serve_fake_smtp() -> (String, i64, Receiver<String>) {
    let ln = TcpListener::bind("127.0.0.1:0").unwrap();
    let port = ln.local_addr().unwrap().port();
    let (tx, rx) = mpsc::channel();
    thread::spawn(move || {
        let Ok((conn, _)) = ln.accept() else { return };
        let mut w = conn.try_clone().unwrap();
        let mut data = String::new();
        let _ = w.write_all(b"220 fake\r\n");
        for line in BufReader::new(conn).lines() {
            let Ok(line) = line else { return };
            let cmd = line
                .split(' ')
                .next()
                .unwrap_or_default()
                .to_ascii_uppercase();
            let reply: &[u8] = match cmd.as_str() {
                "QUIT" => {
                    let _ = w.write_all(b"221 bye\r\n");
                    let _ = tx.send(data);
                    return;
                }
                "EHLO" => b"250-fake\r\n250 AUTH PLAIN\r\n",
                "AUTH" => b"235 ok\r\n",
                "DATA" => b"354 go\r\n",
                "MAIL" | "RCPT" => b"250 ok\r\n",
                _ if line == "." => b"250 ok\r\n",
                _ => {
                    data.push_str(&line);
                    data.push('\n');
                    continue;
                }
            };
            let _ = w.write_all(reply);
        }
    });
    ("127.0.0.1".into(), i64::from(port), rx)
}

/// 아무도 듣지 않는 포트(Go `closedPort`).
fn closed_port() -> String {
    let ln = TcpListener::bind("127.0.0.1:0").unwrap();
    ln.local_addr().unwrap().port().to_string()
}

fn s(name: &str, v: &str) -> Rc<dyn Spec> {
    lit(name, v.to_string())
}

fn without(all: &[Rc<dyn Spec>], i: usize) -> Vec<Rc<dyn Spec>> {
    let mut v = all.to_vec();
    v.remove(i);
    v
}

fn cat(a: &[Rc<dyn Spec>], b: &[Rc<dyn Spec>]) -> Vec<Rc<dyn Spec>> {
    a.iter().chain(b).cloned().collect()
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/mail"))
        .unwrap();
}

#[test]
fn test_b_encode() {
    assert_eq!(b_encode("Hi"), "Hi");
    assert_eq!(b_encode("a\tb"), "a\tb");
    assert_eq!(b_encode("안녕"), "=?utf-8?b?7JWI64WV?=");
    // Go mime.BEncoding.Encode("utf-8", strings.Repeat("가", 20)): 45바이트마다 나눈다.
    let long = b_encode(&"가".repeat(20));
    assert_eq!(long.matches("=?utf-8?b?").count(), 2, "{long}");
    assert!(long.split(' ').all(|w| w.len() <= 75), "{long}");
}

#[test]
fn test_query_escape() {
    assert_eq!(query_escape("a+b c/~-_.é"), "a%2Bb+c%2F~-_.%C3%A9");
}

#[test]
fn test_deliver() {
    let _g = lock();
    env::set_var("SMTP_USERNAME", "u");
    env::set_var("SMTP_PASSWORD", "p");
    let (host, port, got) = serve_fake_smtp();
    let cfg = SmtpConfig {
        host,
        port,
        from: "a@x.test".into(),
        base: String::new(),
    };
    deliver(&cfg, "b@x.test", "안녕", "plain body", "test");
    let msg = got.recv().unwrap();
    for want in [
        "From: a@x.test",
        "To: b@x.test",
        "Subject: =?utf-8?b?7JWI64WV?=",
        "plain body",
    ] {
        assert!(msg.contains(want), "message {msg:?} lacks {want:?}");
    }
    let closed = SmtpConfig {
        host: "127.0.0.1".into(),
        port: closed_port().parse().unwrap(),
        from: "a@x.test".into(),
        base: String::new(),
    };
    deliver(&closed, "b@x.test", "Hi", "body", "test");
}

#[test]
fn test_header_injection() {
    let _g = lock();
    let evil = "Hi\r\nBcc: victim@evil.test";
    let (host, port, got) = serve_fake_smtp();
    let base = vec![
        s("host", &host),
        lit("port", port),
        s("from", "a@x.test"),
        s("body", "b"),
    ];
    send_email(
        &MapContext::new(),
        &cat(&base, &[s("to", "b@x.test"), s("subject", evil)]),
    )
    .unwrap();
    let msg = got.recv().unwrap();
    assert!(
        !msg.contains("\nBcc:") && !msg.starts_with("Bcc:") && msg.contains("Subject: =?utf-8?b?"),
        "send_email subject injected a header: {msg:?}"
    );
    assert!(
        send_email(
            &MapContext::new(),
            &cat(
                &base,
                &[
                    s("to", "b@x.test\r\nBcc: victim@evil.test"),
                    s("subject", "Hi")
                ]
            )
        )
        .is_err(),
        "CR/LF in to"
    );

    let (host, port, got) = serve_fake_smtp();
    env::set_var("SMTP_HOST", &host);
    env::set_var("SMTP_PORT", port.to_string());
    env::set_var("SMTP_FROM", "a@x.test");
    let mut data = AnyMap::new();
    data.insert(
        "name".into(),
        Rc::new(r#"<a href="https://evil.test">click</a>"#.to_string()),
    );
    let specs = [
        s("to", "b@x.test"),
        s("subject", evil),
        s("template-name", "<p>{name}</p>"),
        lit("data", data),
    ];
    send_template_email(&MapContext::new(), &specs).unwrap();
    let msg = got.recv().unwrap();
    assert!(
        !msg.contains("\nBcc:") && !msg.contains("<a href=") && msg.contains("&lt;a href="),
        "send_template_email: {msg:?}"
    );
}

#[test]
fn test_load_smtp_config() {
    let _g = lock();
    env::set_var("SMTP_HOST", "");
    env::set_var("SMTP_PORT", "-1");
    env::set_var("MAIL_FROM", "");
    env::set_var("APP_BASE_URL", "");
    let (cfg, ok) = load_smtp_config("d@x.test", "http://default.test/");
    assert!(!ok);
    assert_eq!(
        (cfg.port, cfg.from.as_str(), cfg.base.as_str()),
        (587, "d@x.test", "http://default.test")
    );
    env::set_var("SMTP_HOST", " smtp.test ");
    env::set_var("SMTP_PORT", "2525");
    env::set_var("MAIL_FROM", "m@x.test");
    env::set_var("APP_BASE_URL", "https://app.test//");
    let (cfg, ok) = load_smtp_config("d@x.test", "http://default.test");
    assert!(ok);
    assert_eq!(
        cfg,
        SmtpConfig {
            host: "smtp.test".into(),
            port: 2525,
            from: "m@x.test".into(),
            base: "https://app.test".into(),
        }
    );
}

#[test]
fn test_mail_options() {
    type Case = (
        &'static str,
        Vec<Rc<dyn Spec>>,
        (&'static str, &'static str, &'static str),
        bool,
    );
    let cases: Vec<Case> = vec![
        (
            "mistyped label",
            vec![lit("kind", 1i64)],
            ("", "", ""),
            true,
        ),
        (
            "mistyped default-from",
            vec![lit("default-from", 1i64)],
            ("", "", ""),
            true,
        ),
        (
            "mistyped default-base-url",
            vec![lit("default-base-url", 1i64)],
            ("", "", ""),
            true,
        ),
        ("missing", vec![], ("", "", ""), false),
        (
            "given",
            vec![
                s("kind", "reset"),
                s("default-from", "a@x.test"),
                s("default-base-url", "https://x.test"),
            ],
            ("reset", "a@x.test", "https://x.test"),
            false,
        ),
    ];
    for (name, specs, want, want_err) in cases {
        match mail_options(&MapContext::new(), &specs, "kind") {
            Ok((l, f, b)) => {
                assert!(!want_err, "{name}: want error");
                assert_eq!((l.as_str(), f.as_str(), b.as_str()), want, "{name}");
            }
            Err(e) => assert!(want_err, "{name}: {e}"),
        }
    }
}

#[test]
fn test_render_body() {
    let cases: [(&str, &str, Value, Option<&str>); 6] = [
        ("parse error", "{name", Value::Null, None),
        ("unmatched close", "name}", json!({}), None),
        ("execution error", "{name.first}", json!({"name": 1}), None),
        ("missing name", "{other}", json!({"name": 1}), None),
        (
            "rendered",
            "Hi {name}",
            json!({"name": "Kim"}),
            Some("Hi Kim"),
        ),
        (
            "escaped braces",
            "{{x}} {n}",
            json!({"n": 2}),
            Some("{x} 2"),
        ),
    ];
    for (name, src, data, want) in cases {
        match (render_body(src, &data), want) {
            (Ok(got), Some(w)) => assert_eq!(got, w, "{name}"),
            (Err(_), None) => {}
            (got, _) => panic!("{name}: {:?}", got.map_err(|e| e.to_string())),
        }
    }
}

#[test]
fn test_send_account_mail_errors() {
    let _g = lock();
    env::set_var("SMTP_HOST", "");
    let required = vec![s("subject", "s"), s("link-path", "/p"), s("body", "b")];
    let ctx = MapContext::new();
    for i in 0..required.len() {
        assert!(
            send_account_mail(&ctx, &without(&required, i)).is_err(),
            "without input {i}"
        );
    }
    for name in ["to", "token", "purpose", "default-from", "default-base-url"] {
        assert!(
            send_account_mail(&ctx, &cat(&[lit(name, 1i64)], &required)).is_err(),
            "type error for {name}"
        );
    }
    for src in ["{", "{missing}"] {
        assert!(
            send_account_mail(
                &ctx,
                &[required[0].clone(), required[1].clone(), s("body", src)]
            )
            .is_err(),
            "template error for {src:?}"
        );
    }
}

#[test]
fn test_send_account_mail() {
    let _g = lock();
    let (host, port, got) = serve_fake_smtp();
    env::set_var("SMTP_HOST", &host);
    env::set_var("SMTP_PORT", port.to_string());
    env::set_var("MAIL_FROM", "");
    env::set_var("APP_BASE_URL", "http://web.test/");
    let base = vec![
        s("subject", "[앱] 비밀번호 재설정"),
        s("link-path", "/reset-password"),
        s(
            "body",
            "열어 주세요.\r\n\r\n{link}\r\n\r\ntoken: {token}\r\n",
        ),
        s("purpose", "password_reset"),
        s("default-from", "no-reply@x.test"),
        s("default-base-url", "http://localhost:5173"),
        out("accepted", &["sent"]),
    ];
    let send = |to: &str, token: &str| {
        let ctx = MapContext::new();
        send_account_mail(&ctx, &cat(&[s("to", to), s("token", token)], &base)).unwrap();
        get::<bool>(&ctx, "sent") == Some(true)
    };
    assert!(send("a@x.test", "a+b"), "accepted must be true");
    let msg = got.recv().unwrap();
    for want in [
        "From: no-reply@x.test",
        "To: a@x.test",
        "Subject: =?utf-8?b?",
        "http://web.test/reset-password?token=a%2Bb",
        "token: a+b",
    ] {
        assert!(msg.contains(want), "message lacks {want:?}:\n{msg}");
    }
    env::set_var("SMTP_PORT", closed_port());
    assert!(
        send("", "t") && send("a@x.test", ""),
        "no recipient or token must be accepted without sending"
    );
    assert!(
        send("a@x.test", "t"),
        "a delivery failure must not change the response"
    );
    env::set_var("SMTP_HOST", "");
    assert!(send("a@x.test", "t"), "disabled delivery must be accepted");
}

#[test]
fn test_send_email() {
    let (host, port, got) = serve_fake_smtp();
    let ctx = MapContext::new();
    let mut all = vec![
        s("host", &host),
        lit("port", port),
        s("username", "u"),
        s("password", "p"),
        s("from", "a@x.test"),
        s("to", "b@x.test"),
        s("subject", "Hi"),
        s("body", "plain body"),
    ];
    send_email(&ctx, &all).unwrap();
    let msg = got.recv().unwrap();
    assert!(
        msg.contains("Subject: Hi") && msg.contains("plain body"),
        "message {msg:?}"
    );
    let names = [
        "host", "port", "username", "password", "from", "to", "subject", "body",
    ];
    for (i, name) in names.iter().enumerate() {
        let specs = cat(&without(&all, i), &[lit(name, 1.5f64)]);
        assert!(send_email(&ctx, &specs).is_err(), "bad {name}");
    }
    all[1] = lit("port", closed_port().parse::<i64>().unwrap());
    assert!(send_email(&ctx, &all).is_err(), "SMTP error");
}

#[test]
fn test_send_security_notice() {
    let _g = lock();
    let (host, port, got) = serve_fake_smtp();
    env::set_var("SMTP_HOST", &host);
    env::set_var("SMTP_PORT", port.to_string());
    env::set_var("MAIL_FROM", "sec@x.test");
    env::set_var("APP_BASE_URL", "");
    let required = vec![
        s("subject", "바뀜"),
        s(
            "body",
            "이메일이 {detail}(으)로 바뀌었습니다.\r\n보안 활동: {base}/me/activity\r\n",
        ),
    ];
    let opts = vec![
        s("detail", "n@x.test"),
        s("kind", "email_changed"),
        s("default-base-url", "http://localhost:5173"),
    ];
    let ctx = MapContext::new();
    let all = cat(&cat(&[s("to", "old@x.test")], &required), &opts);
    send_security_notice(&ctx, &all).unwrap();
    let msg = got.recv().unwrap();
    for want in [
        "From: sec@x.test",
        "To: old@x.test",
        "n@x.test(으)로",
        "http://localhost:5173/me/activity",
    ] {
        assert!(msg.contains(want), "message lacks {want:?}:\n{msg}");
    }
    env::set_var("SMTP_PORT", closed_port());
    send_security_notice(&ctx, &cat(&[s("to", "")], &required)).unwrap();
    send_security_notice(&ctx, &all).expect("a delivery failure must not be an error");
    env::set_var("SMTP_HOST", "");
    send_security_notice(&ctx, &all).unwrap();
    for i in 0..required.len() {
        assert!(
            send_security_notice(&ctx, &without(&required, i)).is_err(),
            "without input {i}"
        );
    }
    for name in ["to", "detail", "kind"] {
        assert!(
            send_security_notice(&ctx, &cat(&[lit(name, 1i64)], &required)).is_err(),
            "type error for {name}"
        );
    }
    assert!(
        send_security_notice(&ctx, &[required[0].clone(), s("body", "{")]).is_err(),
        "template error"
    );
}

#[test]
fn test_send_template_email() {
    let _g = lock();
    let (host, port, got) = serve_fake_smtp();
    env::set_var("SMTP_HOST", &host);
    env::set_var("SMTP_PORT", port.to_string());
    env::set_var("SMTP_FROM", "a@x.test");
    let ctx = MapContext::new();
    let all = vec![
        s("to", "b@x.test"),
        s("subject", "Hi"),
        s("template-name", "<h1>Hello</h1>"),
    ];
    let data: HashMap<String, String> = HashMap::from([("name".into(), "Kim".into())]);
    let with_data = [
        all[0].clone(),
        all[1].clone(),
        s("template-name", "<h1>Hello {name}</h1>"),
        lit("data", data),
    ];
    send_template_email(&ctx, &with_data).unwrap();
    let msg = got.recv().unwrap();
    assert!(
        msg.contains("text/html") && msg.contains("<h1>Hello Kim</h1>"),
        "message {msg:?}"
    );
    for i in 0..all.len() {
        assert!(
            send_template_email(&ctx, &without(&all, i)).is_err(),
            "without input {i}"
        );
    }
    for src in ["{", "{missing}"] {
        assert!(
            send_template_email(
                &ctx,
                &[all[0].clone(), all[1].clone(), s("template-name", src)]
            )
            .is_err(),
            "template error for {src:?}"
        );
    }
    env::set_var("SMTP_PORT", closed_port());
    assert!(send_template_email(&ctx, &all).is_err(), "SMTP error");
}

#[test]
fn test_request_response_types() {
    let req = SendEmailRequest {
        port: 587,
        ..Default::default()
    };
    assert_eq!(req.port, 587);
    assert_eq!(SendEmailResponse::default(), SendEmailResponse {});
    let t = SendTemplateEmailRequest {
        template_name: "x".into(),
        ..Default::default()
    };
    assert_eq!(t.template_name, "x");
    assert_eq!(
        SendTemplateEmailResponse::default(),
        SendTemplateEmailResponse {}
    );
}
