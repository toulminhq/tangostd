use std::any::Any;
use std::rc::Rc;
use std::sync::{Mutex, MutexGuard};
use std::time::{Duration, SystemTime, UNIX_EPOCH};

use jsonwebtoken::{encode, Algorithm, EncodingKey, Header};
use serde_json::{json, Value};
use tangine::{Context, MapContext, Spec};

use super::claims_to_map::claims_to_map;
use super::current_config::current_config;
use super::hash_password::BCRYPT_COST;
use super::jwt_secret::{jwt_secret, MIN_SECRET_LEN};
use super::parse_token::parse_token;
use super::plain_numbers::plain_numbers;
use super::refresh_token_hash::refresh_token_hash;
use super::sign_token::{sign_token, REFRESH_TYP};
use super::verify_password::ERR_MISMATCH;
use super::*;
use crate::internal::testutil::{at, ctx_of, get, lit, lit_rc, out};
use crate::internal::{AnyList, AnyMap};

/// 패키지 설정과 환경 변수를 건드리는 시험을 차례로 돌린다.
static GLOBAL: Mutex<()> = Mutex::new(());

fn lock() -> MutexGuard<'static, ()> {
    GLOBAL.lock().unwrap_or_else(|e| e.into_inner())
}

const TEST_SECRET: &str = "test-secret-test-secret-test-secret-xx";
const MIN: Duration = Duration::from_secs(60);
const HOUR: Duration = Duration::from_secs(3600);

/// 잠근 동안 설정을 쓰고, 끝나면 빈 설정으로 되돌린다(Go `t.Cleanup(Configure(Config{}))`).
struct CfgGuard(#[allow(dead_code)] MutexGuard<'static, ()>);

impl Drop for CfgGuard {
    fn drop(&mut self) {
        configure(Config::default());
    }
}

fn guard() -> CfgGuard {
    CfgGuard(lock())
}

/// Go `useJWTConfig`: JWT_SECRET과 access 1분·refresh 1시간 설정.
fn use_jwt_config() -> CfgGuard {
    let g = guard();
    std::env::set_var("JWT_SECRET", TEST_SECRET);
    configure(jwt_cfg(MIN, HOUR));
    g
}

fn jwt_cfg(access_ttl: Duration, refresh_ttl: Duration) -> Config {
    Config {
        secret_env: "JWT_SECRET".into(),
        access_ttl,
        refresh_ttl,
        ..Config::default()
    }
}

/// Go `sampleClaim`(JSON 태그를 단 구조체)에 해당하는 JSON 객체.
fn sample(user_id: i64, email: &str, role: &str, org_id: i64) -> Value {
    json!({"user_id": user_id, "email": email, "role": role, "org_id": org_id})
}

fn hs(alg: Algorithm, claims: &Value, secret: &str) -> String {
    encode(
        &Header::new(alg),
        claims,
        &EncodingKey::from_secret(secret.as_bytes()).unwrap(),
    )
    .unwrap()
}

fn sign(ttl: Duration, ttl_name: &str, claims: &Value) -> String {
    sign_token(&current_config(), ttl, ttl_name, Some(claims))
        .unwrap()
        .0
}

fn evidence(ev: &Option<Rc<dyn Any>>) -> String {
    ev.as_ref()
        .unwrap()
        .downcast_ref::<String>()
        .unwrap()
        .clone()
}

fn claims_of(v: Rc<dyn Any>) -> AnyMap {
    v.downcast_ref::<AnyMap>().unwrap().clone()
}

fn i64_of(m: &AnyMap, k: &str) -> Option<i64> {
    m.get(k).and_then(|v| v.downcast_ref::<i64>().copied())
}

fn str_of(m: &AnyMap, k: &str) -> Option<String> {
    m.get(k).and_then(|v| v.downcast_ref::<String>().cloned())
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/auth"))
        .unwrap();
}

#[test]
fn test_claims_to_map() {
    let m = claims_to_map(None).unwrap();
    assert!(m.is_empty());
    let m = claims_to_map(Some(&sample(7, "e", "", 0))).unwrap();
    assert_eq!(m["user_id"], json!(7));
    assert_eq!(m["email"], "e");
    let raw: Value = serde_json::from_str(r#"{"k":"v"}"#).unwrap();
    assert_eq!(claims_to_map(Some(&raw)).unwrap()["k"], "v");
    assert!(
        claims_to_map(Some(&Duration::ZERO)).is_err(),
        "expected marshal error"
    );
    assert!(
        claims_to_map(Some(&"just a string".to_string())).is_err(),
        "expected error for non-object claims"
    );
}

#[test]
fn test_configure() {
    let _g = guard();
    configure(Config {
        secret_env: "A".into(),
        access_ttl: MIN,
        mode: "cookie".into(),
        ..Config::default()
    });
    let got = current_config();
    assert!(
        got.secret_env == "A" && got.access_ttl == MIN && got.mode == "cookie",
        "{got:?}"
    );
    configure(Config {
        secret_env: "B".into(),
        ..Config::default()
    });
    let got = current_config();
    assert!(
        got.secret_env == "B" && got.mode.is_empty(),
        "last write must win, {got:?}"
    );
}

#[test]
fn test_current_config() {
    let _g = guard();
    configure(Config::default());
    assert_eq!(current_config(), Config::default());
    configure(Config {
        mode: "hybrid".into(),
        ..Config::default()
    });
    let snap = current_config();
    configure(Config {
        mode: "bearer".into(),
        ..Config::default()
    });
    assert_eq!(snap.mode, "hybrid", "snapshot changed");
}

#[test]
fn test_dummy_hash() {
    let parts: bcrypt::HashParts = DUMMY_HASH.parse().unwrap();
    assert_eq!(parts.get_cost(), BCRYPT_COST);
}

#[test]
fn test_generate_reset_token() {
    let ctx = MapContext::new();
    generate_reset_token(&ctx, &[out("token", &["tok"]), out("hash", &["h"])]).unwrap();
    let tok: String = get(&ctx, "tok").unwrap();
    assert_eq!(tok.len(), 64);
    assert!(ctx.get("h").is_some());
}

#[test]
fn test_hash_password() {
    let ctx = MapContext::new();
    let o = || out("hashed-password", &["h"]);
    hash_password(&ctx, &[lit("password", "s3cret".to_string()), o()]).unwrap();
    let hash: String = get(&ctx, "h").unwrap();
    assert!(
        bcrypt::verify("s3cret", &hash).unwrap(),
        "{hash} is not a bcrypt hash of the password"
    );
    assert!(hash.starts_with("$2a$10$"), "{hash}");
    assert!(
        hash_password(&ctx, &[o()]).is_err(),
        "expected missing-input error"
    );
    let long = lit("password", "x".repeat(73));
    assert!(
        hash_password(&ctx, &[long, o()]).is_err(),
        "expected bcrypt error over 72 bytes"
    );
    let bad = out("hashed-password", &[]);
    assert!(
        hash_password(&ctx, &[lit("password", "p".to_string()), bad]).is_err(),
        "expected output error"
    );
}

#[test]
fn test_hash_refresh_token() {
    let ctx = MapContext::new();
    let o = || out("hash", &["h"]);
    hash_refresh_token(&ctx, &[lit("token", String::new()), o()]).unwrap();
    assert_eq!(
        get::<String>(&ctx, "h").unwrap(),
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
    );
    hash_refresh_token(&ctx, &[lit("token", "a".to_string()), o()]).unwrap();
    let h: String = get(&ctx, "h").unwrap();
    assert!(h == refresh_token_hash("a") && h != refresh_token_hash("b"));
    assert!(
        hash_refresh_token(&ctx, &[o()]).is_err(),
        "expected missing-token error"
    );
    assert!(
        hash_refresh_token(&ctx, &[lit("token", "a".to_string()), out("hash", &[])]).is_err(),
        "expected hash output error"
    );
}

#[test]
fn test_issue_token_large_id() {
    let _g = use_jwt_config();
    let id: i64 = 9007199254740993; // 2^53 + 1: f64였다면 ...992로 반올림된다.
    let nested: AnyMap = [(
        "ids".to_string(),
        Rc::new(vec![Rc::new(id) as Rc<dyn Any>] as AnyList) as Rc<dyn Any>,
    )]
    .into_iter()
    .collect();
    let user: AnyMap = [
        ("user_id".to_string(), Rc::new(id) as Rc<dyn Any>),
        ("nested".to_string(), Rc::new(nested) as Rc<dyn Any>),
    ]
    .into_iter()
    .collect();
    let ctx = ctx_of(vec![("user", Rc::new(user))]);
    issue_token(
        &ctx,
        &[at("claims", &["user"]), out("access-token", &["tok"])],
    )
    .unwrap();
    let tok: String = get(&ctx, "tok").unwrap();
    verify_token(&ctx, &[lit("token", tok), out("claims", &["claims"])]).unwrap();
    let claims = claims_of(ctx.get("claims").unwrap());
    let nested = claims_of(claims["nested"].clone());
    let ids = nested["ids"].downcast_ref::<AnyList>().unwrap();
    assert_eq!(i64_of(&claims, "user_id"), Some(id), "lost precision");
    assert_eq!(ids[0].downcast_ref::<i64>(), Some(&id), "lost precision");
}

#[test]
fn test_issue_token() {
    let _g = use_jwt_config();
    let src = sample(1, "a@b.c", "admin", 42);
    let ctx = ctx_of(vec![("user", Rc::new(src.clone()))]);
    let specs: Vec<Rc<dyn Spec>> = vec![
        at("claims", &["user"]),
        out("access-token", &["access"]),
        out("expires-at", &["exp"]),
    ];
    issue_token(&ctx, &specs).unwrap();
    let tok: String = get(&ctx, "access").unwrap();
    let exp: SystemTime = get(&ctx, "exp").unwrap();
    assert!(
        exp > SystemTime::now() && exp <= SystemTime::now() + MIN,
        "expires-at {exp:?}"
    );
    let mut claims = parse_token(&tok).unwrap();
    claims.remove("exp");
    claims.remove("jti");
    assert_eq!(Value::Object(claims), src, "claims round-trip");
    issue_token(&ctx, &[]).expect("no claims, no outputs");
    assert!(
        issue_token(&ctx, &[out("access-token", &[])]).is_err(),
        "access-token output error"
    );
    assert!(
        issue_token(&ctx, &[out("expires-at", &[])]).is_err(),
        "expires-at output error"
    );
    configure(Config {
        secret_env: "JWT_SECRET".into(),
        ..Config::default()
    });
    let err = issue_token(&ctx, &[]).unwrap_err();
    assert_eq!(err.to_string(), "auth: AccessTTL not configured");
}

#[test]
fn test_jwt_secret() {
    let _g = guard();
    assert!(
        jwt_secret(&Config::default()).is_err(),
        "SecretEnv not configured"
    );
    let cfg = Config {
        secret_env: "AUTH_TEST_SECRET".into(),
        ..Config::default()
    };
    std::env::set_var("AUTH_TEST_SECRET", "");
    assert_eq!(
        jwt_secret(&cfg).unwrap_err(),
        "auth: AUTH_TEST_SECRET not set"
    );
    std::env::set_var("AUTH_TEST_SECRET", "s".repeat(MIN_SECRET_LEN - 1));
    assert_eq!(
        jwt_secret(&cfg).unwrap_err(),
        "auth: AUTH_TEST_SECRET must be at least 32 bytes"
    );
    let s1 = "1".repeat(MIN_SECRET_LEN);
    std::env::set_var("AUTH_TEST_SECRET", &s1);
    assert_eq!(jwt_secret(&cfg).unwrap(), s1);
    let s2 = "2".repeat(MIN_SECRET_LEN);
    std::env::set_var("AUTH_TEST_SECRET", &s2);
    assert_eq!(jwt_secret(&cfg).unwrap(), s2, "rotation");
    std::env::remove_var("AUTH_TEST_SECRET");
}

#[test]
fn test_new_opaque_token() {
    use sha2::{Digest, Sha256};
    let ctx = MapContext::new();
    let specs = [out("token", &["tok"]), out("hash", &["h"])];
    new_opaque_token(&ctx, &specs).unwrap();
    let tok: String = get(&ctx, "tok").unwrap();
    let h: String = get(&ctx, "h").unwrap();
    assert_eq!(hex::decode(&tok).unwrap().len(), 32);
    assert_eq!(h, hex::encode(Sha256::digest(tok.as_bytes())));
    new_opaque_token(&ctx, &specs).unwrap();
    assert_ne!(
        get::<String>(&ctx, "tok").unwrap(),
        tok,
        "two tokens must differ"
    );
    assert!(
        new_opaque_token(&ctx, &[out("token", &[])]).is_err(),
        "token output error"
    );
    assert!(
        new_opaque_token(&ctx, &[out("hash", &[])]).is_err(),
        "hash output error"
    );
}

#[test]
fn test_parse_token_requires_exp() {
    let _g = use_jwt_config();
    let no_exp = hs(Algorithm::HS256, &json!({"user_id": 1}), TEST_SECRET);
    assert!(
        parse_token(&no_exp).is_err(),
        "expected error for a token without exp"
    );
}

#[test]
fn test_parse_token() {
    let _g = use_jwt_config();
    let tok = sign(MIN, "AccessTTL", &sample(0, "", "admin", 0));
    assert_eq!(parse_token(&tok).unwrap()["role"], "admin");
    let past = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_secs()
        - 60;
    let bad = [
        "garbage.not.jwt".to_string(),
        // alg=none, payload {"user_id":1}, 빈 서명.
        "eyJhbGciOiJub25lIiwidHlwIjoiSldUIn0.eyJ1c2VyX2lkIjoxfQ.".to_string(),
        hs(Algorithm::HS256, &json!({"a": 1}), "other-secret"),
        hs(Algorithm::HS256, &json!({"exp": past}), TEST_SECRET),
        hs(Algorithm::HS512, &json!({"a": 1}), TEST_SECRET),
    ];
    for b in &bad {
        assert!(parse_token(b).is_err(), "expected error for {b:?}");
    }
    configure(Config::default());
    assert!(
        parse_token(&tok).is_err(),
        "expected error without SecretEnv"
    );
}

#[test]
fn test_plain_numbers() {
    let input = json!({
        "id": 9007199254740993i64,
        "f": 1.5,
        "big": 1e30,
        "list": [2, "s"],
        "s": "x",
    });
    let got = claims_of(plain_numbers(&input));
    assert_eq!(got.len(), 5);
    assert_eq!(i64_of(&got, "id"), Some(9007199254740993));
    assert_eq!(got["f"].downcast_ref::<f64>(), Some(&1.5));
    assert_eq!(got["big"].downcast_ref::<f64>(), Some(&1e30));
    let list = got["list"].downcast_ref::<AnyList>().unwrap();
    assert_eq!(list[0].downcast_ref::<i64>(), Some(&2));
    assert_eq!(list[1].downcast_ref::<String>().unwrap(), "s");
    assert_eq!(str_of(&got, "s").as_deref(), Some("x"));
}

#[test]
fn test_refresh_rotate() {
    let _g = use_jwt_config();
    let ctx = MapContext::new();
    let claims = json!({"user_id": 9007199254740993i64, "role": "admin", "org_id": 42});
    let input = |tok: &str| lit("refresh-token", tok.to_string());
    let names = [
        ("claims", "claims"),
        ("old-hash", "old"),
        ("access-token", "access"),
        ("refresh-token", "refresh"),
        ("refresh-hash", "refresh-hash"),
        ("expires-at", "exp"),
    ];
    let outs: Vec<Rc<dyn Spec>> = names.iter().map(|(n, p)| out(n, &[p])).collect();
    let tok = sign(2 * HOUR, "RefreshTTL", &claims);
    assert!(
        refresh_rotate(&ctx, &[]).is_err(),
        "expected missing-input error"
    );
    let err = refresh_rotate(&ctx, &[input("garbage.not.jwt")]).unwrap_err();
    assert!(
        err.to_string().starts_with("auth: verify refresh token:"),
        "{err}"
    );
    let access0 = sign(MIN, "AccessTTL", &claims);
    let err = refresh_rotate(&ctx, &[input(&access0)]).unwrap_err();
    assert_eq!(err.to_string(), "auth: access token used as refresh token");

    // 성공: 같은 claims로 다시 서명, 옛 토큰과 새 토큰의 해시.
    let mut specs = vec![input(&tok)];
    specs.extend(outs.iter().cloned());
    refresh_rotate(&ctx, &specs).unwrap();
    let c = claims_of(ctx.get("claims").unwrap());
    assert!(
        c.len() == 3
            && i64_of(&c, "user_id") == Some(9007199254740993)
            && i64_of(&c, "org_id") == Some(42)
            && str_of(&c, "role").as_deref() == Some("admin"),
        "claims (exp/jti/typ dropped)"
    );
    assert_eq!(
        get::<String>(&ctx, "old").unwrap(),
        refresh_token_hash(&tok)
    );
    let new_refresh: String = get(&ctx, "refresh").unwrap();
    assert_ne!(new_refresh, tok);
    assert_eq!(
        get::<String>(&ctx, "refresh-hash").unwrap(),
        refresh_token_hash(&new_refresh)
    );
    let exp: SystemTime = get(&ctx, "exp").unwrap();
    assert!(
        exp >= SystemTime::now() + 59 * MIN,
        "expires-at must be about now+1h"
    );
    let a = parse_token(&get::<String>(&ctx, "access").unwrap()).unwrap();
    assert!(
        a["user_id"] == json!(9007199254740993i64) && !a.contains_key("typ"),
        "{a:?}"
    );
    let r = parse_token(&new_refresh).unwrap();
    assert!(r["org_id"] == json!(42) && r["typ"] == REFRESH_TYP, "{r:?}");

    // 출력마다 하나씩 실패.
    for (i, (name, _)) in names.iter().enumerate() {
        let mut bad = vec![input(&tok)];
        bad.extend(outs.iter().cloned());
        bad[i + 1] = out(name, &[]);
        assert!(
            refresh_rotate(&ctx, &bad).is_err(),
            "expected output error for {name}"
        );
    }

    // 서명 실패: 토큰 발급 뒤 TTL을 없앴다.
    configure(jwt_cfg(Duration::ZERO, HOUR));
    let err = refresh_rotate(&ctx, &[input(&tok)]).unwrap_err();
    assert!(
        err.to_string().starts_with("auth: issue access token:"),
        "{err}"
    );
    configure(jwt_cfg(MIN, Duration::ZERO));
    let err = refresh_rotate(&ctx, &[input(&tok)]).unwrap_err();
    assert!(
        err.to_string().starts_with("auth: issue refresh token:"),
        "{err}"
    );
}

#[test]
fn test_refresh_token_hash() {
    assert_eq!(
        refresh_token_hash(""),
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
    );
    assert_ne!(refresh_token_hash("a"), refresh_token_hash("b"));
}

#[test]
fn test_refresh_token() {
    let _g = use_jwt_config();
    let ctx = MapContext::new();
    let mut claims = AnyMap::new();
    claims.insert("user_id".into(), Rc::new(7i64));
    let specs = [
        lit_rc("claims", Rc::new(claims)),
        out("refresh-token", &["r"]),
        out("expires-at", &["r-exp"]),
        out("hash", &["r-hash"]),
    ];
    refresh_token(&ctx, &specs).unwrap();
    let tok: String = get(&ctx, "r").unwrap();
    assert_eq!(
        get::<String>(&ctx, "r-hash").unwrap(),
        refresh_token_hash(&tok)
    );
    let exp: SystemTime = get(&ctx, "r-exp").unwrap();
    assert!(
        exp >= SystemTime::now() + 59 * MIN,
        "expires-at must be about now+1h"
    );
    assert_eq!(parse_token(&tok).unwrap()["user_id"], json!(7));
    for name in ["refresh-token", "expires-at", "hash"] {
        assert!(
            refresh_token(&ctx, &[out(name, &[])]).is_err(),
            "expected {name} output error"
        );
    }
    configure(jwt_cfg(MIN, Duration::ZERO));
    let err = refresh_token(&ctx, &[]).unwrap_err();
    assert_eq!(err.to_string(), "auth: RefreshTTL not configured");
}

#[test]
fn test_sign_token() {
    let _g = use_jwt_config();
    let cfg = current_config();
    let before = SystemTime::now();
    let claims = sample(5, "", "", 0);
    let (tok, exp) = sign_token(&cfg, MIN, "AccessTTL", Some(&claims)).unwrap();
    assert!(!tok.is_empty());
    assert!(
        exp >= before + MIN && exp <= SystemTime::now() + MIN,
        "exp not now+1m"
    );
    let parsed = parse_token(&tok).unwrap();
    assert_eq!(parsed["user_id"], json!(5));
    let secs = exp.duration_since(UNIX_EPOCH).unwrap().as_secs();
    assert_eq!(parsed["exp"], json!(secs));
    assert_eq!(parsed["jti"].as_str().unwrap().len(), 32);
    let (tok2, _) = sign_token(&cfg, MIN, "AccessTTL", Some(&claims)).unwrap();
    assert_ne!(
        tok2, tok,
        "same claims in the same second must still differ"
    );
    assert!(
        sign_token(&Config::default(), MIN, "AccessTTL", None).is_err(),
        "secret error"
    );
    assert_eq!(
        sign_token(&cfg, Duration::ZERO, "RefreshTTL", None).unwrap_err(),
        "auth: RefreshTTL not configured"
    );
    let err = sign_token(&cfg, MIN, "AccessTTL", Some(&"scalar".to_string())).unwrap_err();
    assert!(err.starts_with("auth: marshal claims:"), "{err}");
}

#[test]
fn test_sign_token_typ() {
    let _g = use_jwt_config();
    let cfg = current_config();
    let (access, _) = sign_token(&cfg, MIN, "AccessTTL", None).unwrap();
    let (refresh, _) = sign_token(&cfg, HOUR, "RefreshTTL", None).unwrap();
    assert!(
        !parse_token(&access).unwrap().contains_key("typ"),
        "access token has typ"
    );
    assert_eq!(parse_token(&refresh).unwrap()["typ"], REFRESH_TYP);
}

#[test]
fn test_verify_password() {
    let ctx = MapContext::new();
    let hash = bcrypt::hash("s3cret", 4).unwrap();
    let specs =
        |h: Rc<dyn Any>, p: &str| vec![lit_rc("password-hash", h), lit("password", p.to_string())];
    let s = |v: &str| Rc::new(v.to_string()) as Rc<dyn Any>;
    let (v, ev) = verify_password(&ctx, &specs(s(&hash), "s3cret")).unwrap();
    assert!(v == 1.0 && ev.is_none(), "match");
    let (v, ev) = verify_password(&ctx, &specs(s(&hash), "wrong")).unwrap();
    assert!(v == -1.0 && evidence(&ev) == ERR_MISMATCH, "mismatch");
    let (v, ev) = verify_password(&ctx, &specs(s(DUMMY_HASH), "anything")).unwrap();
    assert!(v == -1.0 && ev.is_some(), "DummyHash");
    let (v, ev) = verify_password(&ctx, &specs(s("short"), "x")).unwrap();
    assert!(
        v == -1.0 && ev.is_some() && evidence(&ev) != ERR_MISMATCH,
        "bad hash"
    );
    let (v, ev) = verify_password(&ctx, &[lit("password", "x".to_string())]).unwrap();
    assert!(
        v == -1.0 && evidence(&ev) == ERR_NO_PASSWORD_HASH,
        "missing hash"
    );
    let (v, ev) = verify_password(&ctx, &specs(s(""), "dummy")).unwrap();
    assert!(
        v == -1.0 && evidence(&ev) == ERR_NO_PASSWORD_HASH,
        "empty hash"
    );
    let (v, ev) = verify_password(&ctx, &specs(Rc::new(42i64), "x")).unwrap();
    assert!(
        v == -1.0 && ev.is_some() && evidence(&ev) != ERR_NO_PASSWORD_HASH,
        "mistyped hash"
    );
    let (v, ev) = verify_password(&ctx, &[lit("password-hash", hash)]).unwrap();
    assert!(v == -1.0 && ev.is_some(), "missing password");
}

#[test]
fn test_verify_token_refuses_refresh() {
    let _g = use_jwt_config();
    let claims = sample(9, "", "", 0);
    let access = sign(MIN, "AccessTTL", &claims);
    let refresh = sign(HOUR, "RefreshTTL", &claims);
    let o = || out("claims", &["me"]);
    verify_token(&MapContext::new(), &[lit("token", access), o()]).expect("access token");
    let err = verify_token(&MapContext::new(), &[lit("token", refresh), o()]).unwrap_err();
    assert_eq!(err.to_string(), "auth: refresh token used as access token");
}

#[test]
fn test_verify_token() {
    let _g = use_jwt_config();
    let tok = sign(MIN, "AccessTTL", &sample(9, "", "user", 0));
    let ctx = MapContext::new();
    let input = || lit("token", tok.clone());
    verify_token(&ctx, &[input(), out("claims", &["me"])]).unwrap();
    let claims = claims_of(ctx.get("me").unwrap());
    assert!(
        i64_of(&claims, "user_id") == Some(9) && str_of(&claims, "role").as_deref() == Some("user")
    );
    assert!(
        verify_token(&ctx, &[]).is_err(),
        "expected missing-input error"
    );
    assert!(
        verify_token(&ctx, &[lit("token", "garbage.not.jwt".to_string())]).is_err(),
        "expected invalid-token error"
    );
    assert!(
        verify_token(&ctx, &[input(), out("claims", &[])]).is_err(),
        "expected output error"
    );
}
