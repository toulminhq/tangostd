use std::any::Any;
use std::error::Error;
use std::io::{BufRead, BufReader, Write};
use std::net::TcpListener;
use std::rc::Rc;
use std::sync::{Arc, Mutex, MutexGuard};
use std::time::{SystemTime, UNIX_EPOCH};

use toulmin::{Context, Graph, MapContext, Spec, TraceEntry};
use ureq::http::Uri;

use super::allowed_tokeninfo_url::allowed_tokeninfo_url;
use super::base_url::base_url;
use super::check_claims::check_claims;
use super::claim::claim;
use super::claims_exp::claims_exp;
use super::claims_fact::claims_fact;
use super::claims_graph::CLAIMS_GRAPH;
use super::consts::{DEFAULT_BASE_URL, MAX_BODY_LEN, MAX_TOKEN_LEN};
use super::first_rebuttal::first_rebuttal;
use super::get_tokeninfo::get_tokeninfo;
use super::identity_parts::identity_parts;
use super::is_base64url_part::is_base64url_part;
use super::is_jwt_shape::is_jwt_shape;
use super::rule_audience_mismatch::audience_mismatch;
use super::rule_email_not_verified::email_not_verified;
use super::rule_google_vouches::google_vouches;
use super::rule_invalid_exp::invalid_exp;
use super::rule_missing_identity::missing_identity;
use super::rule_token_expired::token_expired;
use super::rule_unexpected_issuer::unexpected_issuer;
use super::tokeninfo::Tokeninfo;
use super::*;
use crate::errors::ServiceError;
use crate::internal::testutil::{get, lit};
use crate::internal::AnyMap;

/// 환경 변수를 건드리는 시험을 차례로 돌린다(Go `t.Setenv`).
static GLOBAL: Mutex<()> = Mutex::new(());

fn lock() -> MutexGuard<'static, ()> {
    GLOBAL.lock().unwrap_or_else(|e| e.into_inner())
}

const TEST_CLIENT_ID: &str = "test-client.apps.googleusercontent.com";
const BASE_ENV: &str = "TANGOSTD_GOOGLE_TEST_BASE";
const CLIENT_ENV: &str = "TANGOSTD_GOOGLE_TEST_CLIENT_ID";

type RuleFn =
    fn(&dyn Context, &[Rc<dyn Spec>]) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;

fn set_env(k: &str, v: &str) {
    std::env::set_var(k, v);
}

fn s(v: &str) -> Rc<dyn Any> {
    Rc::new(v.to_string())
}

fn map(kv: &[(&str, &str)]) -> AnyMap {
    kv.iter().map(|(k, v)| (k.to_string(), s(v))).collect()
}

fn str_of(m: &AnyMap, k: &str) -> String {
    claim(m, k)
}

fn unix_now() -> i64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_secs() as i64
}

/// Go `statusOf`: `ServiceError`의 상태(아니면 0).
fn status_of(r: &Result<(), Box<dyn Error>>) -> i64 {
    match r {
        Err(e) => e.downcast_ref::<ServiceError>().map_or(0, |se| se.status),
        Ok(()) => 0,
    }
}

/// Go `validInfo`: 검사를 통과하는 tokeninfo.
fn valid_info() -> AnyMap {
    let exp = (unix_now() + 3600).to_string();
    map(&[
        ("iss", "https://accounts.google.com"),
        ("aud", TEST_CLIENT_ID),
        ("sub", "1234567890"),
        ("email", "Person@Gmail.com"),
        ("email-verified", "true"),
        ("exp", &exp),
        ("name", "홍길동"),
    ])
}

/// Go `fakeGoogle`: Init으로 가짜 클라이언트를 넣는 대신 127.0.0.1의 임의 포트에 status와
/// body로 답하는 서버를 띄운다. 받은 요청 줄을 기록한다.
struct Fake {
    base: String,
    seen: Arc<Mutex<Vec<String>>>,
}

fn fake_google(status: u16, body: &str) -> Fake {
    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let base = format!("http://{}", listener.local_addr().unwrap());
    let seen = Arc::new(Mutex::new(Vec::new()));
    let (rec, body) = (seen.clone(), body.to_string());
    std::thread::spawn(move || {
        for stream in listener.incoming() {
            let Ok(mut stream) = stream else { continue };
            let mut reader = BufReader::new(stream.try_clone().unwrap());
            let mut line = String::new();
            if reader.read_line(&mut line).is_err() {
                continue;
            }
            rec.lock().unwrap().push(line.trim_end().to_string());
            let mut h = String::new();
            while reader.read_line(&mut h).is_ok_and(|n| n > 0) && h != "\r\n" {
                h.clear();
            }
            let head = format!(
                "HTTP/1.1 {status} X\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
                body.len()
            );
            let _ = stream.write_all(head.as_bytes());
            let _ = stream.write_all(body.as_bytes());
        }
    });
    Fake { base, seen }
}

impl Fake {
    fn calls(&self) -> usize {
        self.seen.lock().unwrap().len()
    }
}

/// 아무도 듣지 않는 루프백 주소(전송 오류용).
fn closed_base() -> String {
    let l = TcpListener::bind("127.0.0.1:0").unwrap();
    format!("http://{}", l.local_addr().unwrap())
}

fn tok(v: &str) -> Vec<Rc<dyn Spec>> {
    vec![lit("id-token", v.to_string())]
}

fn with_base(mut specs: Vec<Rc<dyn Spec>>) -> Vec<Rc<dyn Spec>> {
    specs.push(lit("base-url-env", BASE_ENV.to_string()));
    specs
}

fn info_out() -> Rc<dyn Spec> {
    crate::internal::testutil::out("tokeninfo", &["info"])
}

/// Go `validate`: validate_claims를 부르고 google 출력을 돌려준다.
fn validate(info: AnyMap) -> (Option<AnyMap>, Result<(), Box<dyn Error>>) {
    let ctx = MapContext::new();
    let r = validate_claims(
        &ctx,
        &[
            lit("tokeninfo", info),
            lit("client-id-env", CLIENT_ENV.to_string()),
            crate::internal::testutil::out("google", &["g"]),
        ],
    );
    (get::<AnyMap>(&ctx, "g"), r)
}

fn graph_with_info(info: AnyMap) -> MapContext {
    let ctx = MapContext::new();
    ctx.set("tokeninfo", Rc::new(info));
    ctx
}

/// 규칙 시험 공통(Go `fmt.Sprint(ev)`): 판정과 근거 오류 글.
fn run_rule(f: RuleFn, ctx: &dyn Context) -> (f64, String) {
    let (v, ev) = f(ctx, &[]).unwrap();
    let msg = ev
        .map(|e| e.downcast_ref::<Box<dyn Error>>().unwrap().to_string())
        .unwrap_or_else(|| "<nil>".into());
    (v, msg)
}

fn check_rule(name: &str, f: RuleFn, ctx: &dyn Context, want: f64, msg: &str) {
    let (got, ev) = run_rule(f, ctx);
    let want_msg = if want == 1.0 { msg } else { "<nil>" };
    assert!(
        got == want && ev == want_msg,
        "{name}: ({got}, {ev}), want ({want}, {want_msg})"
    );
}

/// Go 시험의 순환 그래프(평가 오류).
fn cyclic_graph() -> Graph {
    fn ok(
        _: &dyn Context,
        _: &[Rc<dyn Spec>],
    ) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
        Ok((1.0, None))
    }
    fn no(
        _: &dyn Context,
        _: &[Rc<dyn Spec>],
    ) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
        Ok((1.0, None))
    }
    let g = Graph::new("cyclic");
    let (a, b) = (g.rule(ok).unwrap(), g.counter(no).unwrap());
    a.attacks(&b).unwrap();
    b.attacks(&a).unwrap();
    g
}

/// claims 그래프를 잠시 바꾼다(Go `claimsGraph = cyclic` + Cleanup).
fn with_graph<T>(g: Graph, f: impl FnOnce() -> T) -> T {
    let saved = CLAIMS_GRAPH.with(|c| c.replace(g));
    let out = f();
    CLAIMS_GRAPH.with(|c| c.replace(saved));
    out
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/google"))
        .unwrap();
}

#[test]
fn test_allowed_tokeninfo_url() {
    let _g = lock();
    for (base, ok) in [
        ("https://oauth2.googleapis.com", true),
        ("https://mock.test:8443", true),
        ("http://127.0.0.1:18090", true),
        ("http://localhost:18090", true),
        ("http://[::1]:18090", true),
        ("http://mock.test:9", false),
        ("http://10.0.0.5", false),
        ("ftp://127.0.0.1", false),
    ] {
        let u: Uri = format!("{base}/tokeninfo").parse().unwrap();
        assert_eq!(allowed_tokeninfo_url(&u), ok, "{base}");
    }
    let ctx = MapContext::new();
    let mut specs = with_base(tok("a.b.c"));
    specs.push(info_out());
    let fake = fake_google(200, r#"{"aud":"x"}"#);
    set_env(BASE_ENV, "http://attacker.test");
    assert_eq!(
        status_of(&fetch_tokeninfo(&ctx, &specs)),
        401,
        "network http base"
    );
    assert_eq!(fake.calls(), 0);
    set_env(BASE_ENV, &fake.base);
    let r = fetch_tokeninfo(&ctx, &specs);
    assert!(r.is_ok() && fake.calls() == 1, "loopback base: {r:?}");
    let fake = fake_google(302, r#"{"aud":"x"}"#);
    set_env(BASE_ENV, &fake.base);
    assert_eq!(status_of(&fetch_tokeninfo(&ctx, &specs)), 401, "status 302");
    let big = format!(r#"{{"name":"{}"}}"#, "a".repeat(MAX_BODY_LEN as usize));
    let fake = fake_google(200, &big);
    set_env(BASE_ENV, &fake.base);
    assert_eq!(
        status_of(&fetch_tokeninfo(&ctx, &specs)),
        401,
        "oversized body"
    );
}

#[test]
fn test_base_url() {
    let _g = lock();
    const ENV: &str = "TANGOSTD_GOOGLE_TEST_BASE_URL";
    for (name, env_name, value, want) in [
        ("no variable name", "", "", DEFAULT_BASE_URL),
        ("unset or blank", ENV, "  ", DEFAULT_BASE_URL),
        (
            "trimmed",
            ENV,
            " http://127.0.0.1:8080// ",
            "http://127.0.0.1:8080",
        ),
    ] {
        set_env(ENV, value);
        assert_eq!(base_url(env_name), want, "{name}");
    }
}

#[test]
fn test_check_claims_messages() {
    let past = (unix_now() - 60).to_string();
    let p = past.as_str();
    let cases: Vec<(&str, Vec<(&str, &str)>, &str)> = vec![
        ("audience", vec![("aud", "x")], "google: audience mismatch"),
        ("issuer", vec![("iss", "x")], "google: unexpected issuer"),
        ("invalid exp", vec![("exp", "x")], "google: invalid exp"),
        ("expired", vec![("exp", p)], "google: token expired"),
        (
            "unverified",
            vec![("email-verified", "false")],
            "google: email not verified",
        ),
        (
            "identity",
            vec![("sub", "")],
            "google: missing subject or email",
        ),
        (
            "all wrong",
            vec![
                ("aud", "x"),
                ("iss", "x"),
                ("exp", "x"),
                ("email-verified", "false"),
                ("sub", ""),
            ],
            "google: audience mismatch",
        ),
        (
            "iss and later",
            vec![("iss", "x"), ("exp", p), ("sub", "")],
            "google: unexpected issuer",
        ),
        (
            "invalid exp and later",
            vec![("exp", "x"), ("email-verified", "false")],
            "google: invalid exp",
        ),
        (
            "expired and later",
            vec![("exp", p), ("email", "bad")],
            "google: token expired",
        ),
        (
            "unverified and identity",
            vec![("email-verified", "no"), ("email", "bad")],
            "google: email not verified",
        ),
    ];
    for (name, mutate, want) in cases {
        let mut info = valid_info();
        for (k, v) in mutate {
            info.insert(k.into(), s(v));
        }
        let got = check_claims(&info, TEST_CLIENT_ID)
            .err()
            .map(|e| e.to_string());
        assert_eq!(got.as_deref(), Some(want), "{name}");
    }
    let got = check_claims(&valid_info(), "").err().map(|e| e.to_string());
    assert_eq!(got.as_deref(), Some("google: client id is not configured"));
    let got = check_claims(&AnyMap::new(), TEST_CLIENT_ID)
        .err()
        .map(|e| e.to_string());
    assert_eq!(
        got.as_deref(),
        Some("google: audience mismatch"),
        "empty tokeninfo"
    );
}

#[test]
fn test_check_claims() {
    let got = check_claims(&valid_info(), TEST_CLIENT_ID).unwrap();
    assert_eq!(
        (
            str_of(&got, "sub"),
            str_of(&got, "email"),
            str_of(&got, "display-name")
        ),
        (
            "1234567890".into(),
            "person@gmail.com".into(),
            "홍길동".into()
        )
    );
    let mut info = valid_info();
    info.insert("name".into(), s("  "));
    let got = check_claims(&info, TEST_CLIENT_ID).unwrap();
    assert_eq!(
        str_of(&got, "display-name"),
        "person",
        "want the email local part"
    );
    info.insert("name".into(), s(&"가".repeat(150)));
    let got = check_claims(&info, TEST_CLIENT_ID).unwrap();
    assert_eq!(
        str_of(&got, "display-name"),
        "가".repeat(100),
        "want 100 chars"
    );
    let r = with_graph(cyclic_graph(), || {
        check_claims(&valid_info(), TEST_CLIENT_ID)
    });
    assert!(r.is_err(), "evaluation error");
}

#[test]
fn test_claim() {
    let mut m = map(&[("sub", "123")]);
    m.insert("exp".into(), Rc::new(9i64));
    for (name, m, key, want) in [
        ("string", &m, "sub", "123"),
        ("missing", &m, "email", ""),
        ("not a string", &m, "exp", ""),
        ("empty map", &AnyMap::new(), "sub", ""),
    ] {
        assert_eq!(claim(m, key), want, "{name}");
    }
}

#[test]
fn test_claims_exp() {
    for (name, info, want) in [
        ("integer", map(&[("exp", "1700000000")]), Some(1700000000)),
        ("padded", map(&[("exp", " 42 ")]), Some(42)),
        ("not an integer", map(&[("exp", "soon")]), None),
        ("missing", AnyMap::new(), None),
    ] {
        assert_eq!(claims_exp(&graph_with_info(info)), want, "{name}");
    }
}

#[test]
fn test_claims_fact() {
    let present = graph_with_info(map(&[("aud", "app")]));
    assert_eq!(claims_fact(&present, "aud"), "app", "claim present");
    assert_eq!(claims_fact(&MapContext::new(), "aud"), "", "no tokeninfo");
    let other = MapContext::new();
    other.set("tokeninfo", s("aud=app"));
    assert_eq!(claims_fact(&other, "aud"), "", "tokeninfo not a map");
}

#[test]
fn test_claims_graph() {
    assert_eq!(
        first_rebuttal(&[]).to_string(),
        "google: claims rejected",
        "empty trace"
    );
    let r = with_graph(cyclic_graph(), || {
        check_claims(&valid_info(), TEST_CLIENT_ID)
    });
    assert!(r.is_err(), "evaluation error must be returned");
}

#[test]
fn test_fetch_tokeninfo_errors() {
    let _g = lock();
    let ctx = MapContext::new();
    let fake = fake_google(200, "{}");
    set_env(BASE_ENV, &fake.base);
    let long = format!("{}.b.c", "a".repeat(4095));
    for bad in [
        "",
        "abc",
        "a.b",
        "a.b.c.d",
        "a..c",
        "a.b.c&aud=x",
        "a.b.c#x",
        "a b.c.d",
        "가.나.다",
        &long,
    ] {
        assert_eq!(
            status_of(&fetch_tokeninfo(&ctx, &with_base(tok(bad)))),
            401,
            "token {bad:?}"
        );
    }
    assert_eq!(fake.calls(), 0, "tokeninfo was called for malformed tokens");
    let fake = fake_google(400, r#"{"error":"invalid_token"}"#);
    set_env(BASE_ENV, &fake.base);
    assert_eq!(
        status_of(&fetch_tokeninfo(&ctx, &with_base(tok("a.b.c")))),
        401,
        "google rejects"
    );
    let fake = fake_google(200, "not json");
    set_env(BASE_ENV, &fake.base);
    assert_eq!(
        status_of(&fetch_tokeninfo(&ctx, &with_base(tok("a.b.c")))),
        401,
        "bad body"
    );
    set_env(BASE_ENV, &closed_base());
    assert_eq!(
        status_of(&fetch_tokeninfo(&ctx, &with_base(tok("a.b.c")))),
        401,
        "transport error"
    );
    set_env(BASE_ENV, "http://[::1");
    assert_eq!(
        status_of(&fetch_tokeninfo(&ctx, &with_base(tok("a.b.c")))),
        401,
        "bad base url"
    );
    let fake = fake_google(200, "{}");
    set_env(BASE_ENV, &fake.base);
    let mut bad_out = with_base(tok("a.b.c"));
    bad_out.push(crate::internal::testutil::out("tokeninfo", &[]));
    assert!(
        fetch_tokeninfo(&ctx, &bad_out).is_err(),
        "expected output error"
    );
    let mut bad_env = tok("a.b.c");
    bad_env.push(lit("base-url-env", 1i64));
    for specs in [vec![], bad_env] {
        let r = fetch_tokeninfo(&ctx, &specs);
        assert!(
            r.is_err() && status_of(&r) == 0,
            "input error must be a plain error, got {r:?}"
        );
    }
}

#[test]
fn test_fetch_tokeninfo() {
    let _g = lock();
    let fake = fake_google(
        200,
        r#"{"iss":"https://accounts.google.com","aud":"cid","sub":"42","email":"a@b.c","email_verified":"true","exp":"9999999999","name":"A"}"#,
    );
    set_env(BASE_ENV, &format!(" {}/ ", fake.base));
    let ctx = MapContext::new();
    let mut specs = with_base(tok("aaa.bbb-_.ccc"));
    specs.push(info_out());
    fetch_tokeninfo(&ctx, &specs).unwrap();
    assert_eq!(
        fake.seen.lock().unwrap()[0],
        "GET /tokeninfo?id_token=aaa.bbb-_.ccc HTTP/1.1"
    );
    let m: AnyMap = get(&ctx, "info").unwrap();
    for (k, v) in [
        ("iss", "https://accounts.google.com"),
        ("aud", "cid"),
        ("sub", "42"),
        ("email", "a@b.c"),
        ("email-verified", "true"),
        ("exp", "9999999999"),
        ("name", "A"),
    ] {
        assert_eq!(str_of(&m, k), v, "{k}");
    }
    // Go는 주입한 클라이언트로 기본 주소 요청을 가로채 확인한다. 여기서는 실제 Google을
    // 부르지 않도록 주소 선택(base_url)만 본다.
    set_env(BASE_ENV, "");
    assert_eq!(
        base_url(BASE_ENV),
        DEFAULT_BASE_URL,
        "unset override must use the default"
    );
}

#[test]
fn test_first_rebuttal() {
    let first: Rc<dyn Any> = Rc::new(Box::<dyn Error>::from("first"));
    let second: Rc<dyn Any> = Rc::new(Box::<dyn Error>::from("second"));
    let entry = |role: &str, activated: bool, ev: Rc<dyn Any>| TraceEntry {
        role: role.into(),
        activated,
        evidence: Some(ev),
        ..Default::default()
    };
    let cases = [
        ("empty trace", vec![], "google: claims rejected"),
        (
            "skipped entries",
            vec![
                entry("rule", true, first.clone()),
                entry("counter", false, first.clone()),
                entry("counter", true, s("text")),
            ],
            "google: claims rejected",
        ),
        (
            "first activated counter",
            vec![
                entry("counter", false, second.clone()),
                entry("counter", true, first.clone()),
                entry("counter", true, second.clone()),
            ],
            "first",
        ),
    ];
    for (name, trace, want) in cases {
        assert_eq!(first_rebuttal(&trace).to_string(), want, "{name}");
    }
}

#[test]
fn test_get_tokeninfo() {
    assert!(get_tokeninfo("http://[::1", "a.b.c").is_err(), "bad base");
    assert!(
        get_tokeninfo("http://example.com", "a.b.c").is_err(),
        "http base off loopback"
    );
    assert!(
        get_tokeninfo(&closed_base(), "a.b.c").is_err(),
        "transport error"
    );
    let fake = fake_google(400, r#"{"error":"invalid_token"}"#);
    assert!(get_tokeninfo(&fake.base, "a.b.c").is_err(), "status 400");
    let fake = fake_google(200, "not json");
    assert!(get_tokeninfo(&fake.base, "a.b.c").is_err(), "bad body");
    let fake = fake_google(200, r#"{"sub":1}"#);
    assert!(
        get_tokeninfo(&fake.base, "a.b.c").is_err(),
        "non-string claim"
    );
    let fake = fake_google(
        200,
        r#"{"iss":"accounts.google.com","aud":"app","sub":"1","email":"a@b.c","email_verified":"true","exp":"9","name":"A"}"#,
    );
    let info = get_tokeninfo(&fake.base, "a.b.c").unwrap();
    let want = Tokeninfo {
        iss: "accounts.google.com".into(),
        aud: "app".into(),
        sub: "1".into(),
        email: "a@b.c".into(),
        email_verified: "true".into(),
        exp: "9".into(),
        name: "A".into(),
    };
    assert_eq!(info, want);
    assert_eq!(
        *fake.seen.lock().unwrap(),
        vec!["GET /tokeninfo?id_token=a.b.c HTTP/1.1"]
    );
}

#[test]
fn test_identity_parts() {
    let long_email = format!("{}@x.com", "a".repeat(250));
    let long_sub = "1".repeat(256);
    for (name, sub, email, want_sub, want_email, want_at, ok) in [
        (
            "valid",
            " 123 ",
            " Person@Gmail.com ",
            "123",
            "person@gmail.com",
            Some(6),
            true,
        ),
        ("blank sub", " ", "a@b.c", "", "a@b.c", Some(1), false),
        ("no at", "1", "person", "1", "person", None, false),
        ("at first", "1", "@b.c", "1", "@b.c", Some(0), false),
        ("at last", "1", "a@", "1", "a@", Some(1), false),
        (
            "long email",
            "1",
            &long_email,
            "1",
            &long_email,
            Some(250),
            false,
        ),
        (
            "long sub",
            &long_sub,
            "a@b.c",
            &long_sub,
            "a@b.c",
            Some(1),
            false,
        ),
    ] {
        let got = identity_parts(sub, email);
        assert_eq!(
            got,
            (want_sub.into(), want_email.into(), want_at, ok),
            "{name}"
        );
    }
}

#[test]
fn test_is_base64url_part() {
    for (part, want) in [
        ("", false),
        ("AZaz09-_", true),
        ("ab=", false),
        ("a+b", false),
        ("가", false),
    ] {
        assert_eq!(is_base64url_part(part), want, "{part:?}");
    }
}

#[test]
fn test_is_jwt_shape() {
    let long = format!("{}.b.c", "a".repeat(MAX_TOKEN_LEN - 3));
    for (name, token, want) in [
        ("jwt", "aa.bb.cc", true),
        ("empty", "", false),
        ("too long", &long, false),
        ("two parts", "a.b", false),
        ("four parts", "a.b.c.d", false),
        ("empty part", "a..c", false),
        ("bad character", "a.b.c&x", false),
    ] {
        assert_eq!(is_jwt_shape(token), want, "{name}");
    }
}

#[test]
fn test_audience_mismatch() {
    for (name, info, want) in [
        ("same audience", map(&[("aud", "app")]), -1.0),
        ("other audience", map(&[("aud", "other")]), 1.0),
        ("no aud", AnyMap::new(), 1.0),
    ] {
        let ctx = graph_with_info(info);
        ctx.set("client-id", s("app"));
        check_rule(
            name,
            audience_mismatch,
            &ctx,
            want,
            "google: audience mismatch",
        );
    }
}

#[test]
fn test_email_not_verified() {
    for (name, v, want) in [
        ("verified", "true", -1.0),
        ("not verified", "false", 1.0),
        ("upper case", "TRUE", 1.0),
    ] {
        let ctx = graph_with_info(map(&[("email-verified", v)]));
        check_rule(
            name,
            email_not_verified,
            &ctx,
            want,
            "google: email not verified",
        );
    }
}

#[test]
fn test_google_vouches() {
    let (v, ev) = google_vouches(&MapContext::new(), &[]).unwrap();
    assert!(v == 1.0 && ev.is_none());
}

#[test]
fn test_invalid_exp() {
    for (name, info, want) in [
        ("integer exp", map(&[("exp", "1700000000")]), -1.0),
        ("non-integer exp", map(&[("exp", "tomorrow")]), 1.0),
        ("missing exp", AnyMap::new(), 1.0),
    ] {
        check_rule(
            name,
            invalid_exp,
            &graph_with_info(info),
            want,
            "google: invalid exp",
        );
    }
}

#[test]
fn test_missing_identity() {
    for (name, sub, email, want) in [
        ("identity", "1", "a@b.c", -1.0),
        ("blank sub", " ", "a@b.c", 1.0),
        ("bad email", "1", "a", 1.0),
    ] {
        let ctx = graph_with_info(map(&[("sub", sub), ("email", email)]));
        check_rule(
            name,
            missing_identity,
            &ctx,
            want,
            "google: missing subject or email",
        );
    }
}

#[test]
fn test_token_expired() {
    for (name, exp, want) in [
        ("future", "1001", -1.0),
        ("unparsable", "x", -1.0),
        ("now", "1000", 1.0),
        ("past", "999", 1.0),
    ] {
        let ctx = graph_with_info(map(&[("exp", exp)]));
        ctx.set("now", Rc::new(1000i64));
        check_rule(name, token_expired, &ctx, want, "google: token expired");
    }
    let ctx = graph_with_info(map(&[("exp", "1")]));
    assert!(token_expired(&ctx, &[]).is_err(), "now missing");
}

#[test]
fn test_unexpected_issuer() {
    for (name, iss, want) in [
        ("bare issuer", "accounts.google.com", -1.0),
        ("https issuer", "https://accounts.google.com", -1.0),
        ("http issuer", "http://accounts.google.com", 1.0),
        ("other issuer", "evil.example", 1.0),
    ] {
        let ctx = graph_with_info(map(&[("iss", iss)]));
        check_rule(
            name,
            unexpected_issuer,
            &ctx,
            want,
            "google: unexpected issuer",
        );
    }
}

#[test]
fn test_validate_claims_output() {
    let _g = lock();
    set_env(CLIENT_ENV, TEST_CLIENT_ID);
    let (g, r) = validate(valid_info());
    r.unwrap();
    let g = g.unwrap();
    assert_eq!(
        (str_of(&g, "sub"), str_of(&g, "email")),
        ("1234567890".into(), "person@gmail.com".into())
    );
}

#[test]
fn test_validate_claims_rejects() {
    let _g = lock();
    set_env(CLIENT_ENV, TEST_CLIENT_ID);
    let past = (unix_now() - 60).to_string();
    let now = unix_now().to_string();
    let long_sub = "1".repeat(256);
    let long_email = format!("{}@x.com", "a".repeat(250));
    let cases: Vec<(&str, &str, Option<Rc<dyn Any>>)> = vec![
        (
            "wrong audience",
            "aud",
            Some(s("other.apps.googleusercontent.com")),
        ),
        ("empty audience", "aud", Some(s(""))),
        ("wrong issuer", "iss", Some(s("https://evil.example"))),
        ("http issuer", "iss", Some(s("http://accounts.google.com"))),
        ("expired", "exp", Some(s(&past))),
        ("expires now", "exp", Some(s(&now))),
        ("non-numeric exp", "exp", Some(s("tomorrow"))),
        ("exp not a string", "exp", Some(Rc::new(9999999999i64))),
        ("email not verified", "email-verified", Some(s("false"))),
        ("email verified case", "email-verified", Some(s("TRUE"))),
        ("missing sub", "sub", Some(s(" "))),
        ("too long sub", "sub", Some(s(&long_sub))),
        ("missing email", "email", None),
        ("email without at", "email", Some(s("person"))),
        ("email starts with at", "email", Some(s("@gmail.com"))),
        ("email ends with at", "email", Some(s("person@"))),
        ("too long email", "email", Some(s(&long_email))),
    ];
    for (name, key, value) in cases {
        let mut info = valid_info();
        match value {
            Some(v) => info.insert(key.into(), v),
            None => info.remove(key),
        };
        assert_eq!(status_of(&validate(info).1), 401, "{name}");
    }
    set_env(CLIENT_ENV, "");
    let mut info = valid_info();
    info.insert("aud".into(), s(""));
    assert_eq!(
        status_of(&validate(info).1),
        401,
        "unset client id must reject even an empty aud"
    );
    let ctx = MapContext::new();
    for specs in [
        vec![lit("client-id-env", "X".to_string())],
        vec![lit("tokeninfo", valid_info())],
        vec![
            lit("tokeninfo", "x".to_string()),
            lit("client-id-env", "X".to_string()),
        ],
    ] {
        let r = validate_claims(&ctx, &specs);
        assert!(
            r.is_err() && status_of(&r) == 0,
            "input error must be a plain error, got {r:?}"
        );
    }
}

#[test]
fn test_validate_claims() {
    let _g = lock();
    set_env(CLIENT_ENV, &format!(" {TEST_CLIENT_ID} "));
    for iss in ["accounts.google.com", "https://accounts.google.com"] {
        let mut info = valid_info();
        info.insert("iss".into(), s(iss));
        let (g, r) = validate(info);
        assert!(r.is_ok(), "iss {iss}: {r:?}");
        let g = g.unwrap();
        assert_eq!(
            (
                str_of(&g, "sub"),
                str_of(&g, "email"),
                str_of(&g, "display-name")
            ),
            (
                "1234567890".into(),
                "person@gmail.com".into(),
                "홍길동".into()
            )
        );
    }
    let mut info = valid_info();
    info.insert("name".into(), s("  "));
    let (g, r) = validate(info.clone());
    assert!(
        r.is_ok() && str_of(&g.unwrap(), "display-name") == "person",
        "fallback display name"
    );
    info.insert("name".into(), s(&"가".repeat(150)));
    let (g, r) = validate(info);
    assert!(
        r.is_ok() && str_of(&g.unwrap(), "display-name").chars().count() == 100,
        "truncate"
    );
}
