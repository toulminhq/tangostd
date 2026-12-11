use std::error::Error;
use std::rc::Rc;
use std::sync::{Mutex, MutexGuard};
use std::time::{Duration, SystemTime, UNIX_EPOCH};

use aes_gcm::aead::Aead;
use aes_gcm::Nonce;
use base64::engine::general_purpose::STANDARD;
use base64::Engine;
use hmac::{Hmac, KeyInit, Mac};
use sha2::Sha256;
use toulmin::{Context, MapContext, Spec};

use super::backup_hash::backup_hash;
use super::decrypt_secret::decrypt_secret;
use super::encodings::{b32, lower_b32};
use super::encrypt_secret::encrypt_secret;
use super::generate_backup_codes::make_codes;
use super::key_inputs::key_inputs;
use super::master_key::master_key;
use super::match_step::match_step;
use super::new_gcm::new_gcm;
use super::normalize_backup_code::normalize_backup_code;
use super::now::NOW;
use super::secret_aad::secret_aad;
use super::sub_key::sub_key;
use super::totp_code::totp_code;
use super::url_escape::{path_escape, query_escape};
use super::*;
use crate::internal::testutil::{get, lit};

/// 환경 변수를 건드리는 시험을 차례로 돌린다(Go `t.Setenv`).
static GLOBAL: Mutex<()> = Mutex::new(());

fn lock() -> MutexGuard<'static, ()> {
    GLOBAL.lock().unwrap_or_else(|e| e.into_inner())
}

const TEST_KEY_ENV: &str = "TANGOSTD_MFA_TEST_KEY";
const TEST_KEY: &str = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";

type DoFn = fn(&dyn Context, &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>>;

fn set_key(v: &str) {
    std::env::set_var(TEST_KEY_ENV, v);
}

fn out(name: &str) -> Rc<dyn Spec> {
    crate::internal::testutil::out(name, &[name])
}

fn bad_out(name: &str) -> Rc<dyn Spec> {
    crate::internal::testutil::out(name, &[])
}

fn key_specs(rest: Vec<Rc<dyn Spec>>) -> Vec<Rc<dyn Spec>> {
    let mut v = vec![
        lit("key-env", TEST_KEY_ENV.to_string()),
        lit("domain", "nisabit".to_string()),
    ];
    v.extend(rest);
    v
}

fn without(all: &[Rc<dyn Spec>], i: usize) -> Vec<Rc<dyn Spec>> {
    all.iter()
        .enumerate()
        .filter(|(j, _)| *j != i)
        .map(|(_, s)| s.clone())
        .collect()
}

/// Go `missingInputs`: 입력을 하나씩 빼면 오류다.
fn missing_inputs(f: DoFn, all: &[Rc<dyn Spec>]) {
    for i in 0..all.len() {
        assert!(
            f(&MapContext::new(), &without(all, i)).is_err(),
            "expected error without input {i}"
        );
    }
}

fn s(v: &str) -> String {
    v.to_string()
}

/// 시험 전용 base32 풀기(대문자, 채움 없음).
fn b32_decode(s: &str) -> Option<Vec<u8>> {
    let alphabet = b"ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
    let (mut buf, mut bits, mut out) = (0u32, 0u32, Vec::new());
    for c in s.bytes() {
        let v = alphabet.iter().position(|&a| a == c)? as u32;
        buf = (buf << 5) | v;
        bits += 5;
        if bits >= 8 {
            bits -= 8;
            out.push((buf >> bits) as u8);
        }
    }
    Some(out)
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/mfa"))
        .unwrap();
}

#[test]
fn test_backup_codes() {
    let _g = lock();
    set_key(TEST_KEY);
    let ctx = MapContext::new();
    let uid = |v: i64| lit("user-id", v);
    generate_backup_codes(&ctx, &key_specs(vec![uid(5), out("codes"), out("hashes")])).unwrap();
    let codes: Vec<String> = get(&ctx, "codes").unwrap();
    let hashes: Vec<String> = get(&ctx, "hashes").unwrap();
    assert!(
        codes.len() == 10 && hashes.len() == 10,
        "got {} codes",
        codes.len()
    );
    let mut seen = std::collections::HashSet::new();
    for (i, code) in codes.iter().enumerate() {
        assert!(
            code.len() == 11 && &code[5..6] == "-" && seen.insert(code.clone()),
            "bad code {code}"
        );
        let typed = format!(" {}\t", code.to_uppercase());
        hash_backup_code(
            &ctx,
            &key_specs(vec![uid(5), lit("code", typed), out("hash")]),
        )
        .unwrap();
        assert_eq!(
            get::<String>(&ctx, "hash").unwrap(),
            hashes[i],
            "must ignore case and spacing"
        );
        hash_backup_code(
            &ctx,
            &key_specs(vec![uid(6), lit("code", code.clone()), out("hash")]),
        )
        .unwrap();
        assert_ne!(
            get::<String>(&ctx, "hash").unwrap(),
            hashes[i],
            "must be bound to the user"
        );
    }
    let gen = key_specs(vec![uid(5)]);
    let hash = key_specs(vec![uid(5), lit("code", s("x"))]);
    missing_inputs(generate_backup_codes, &gen);
    missing_inputs(hash_backup_code, &hash);
    assert!(
        hash_backup_code(&ctx, &key_specs(vec![uid(5), lit("code", 1i64)])).is_err(),
        "expected code type error"
    );
    let mut bad = gen.clone();
    bad.push(bad_out("codes"));
    assert!(
        generate_backup_codes(&ctx, &bad).is_err(),
        "expected output error"
    );
    set_key("");
    assert!(
        generate_backup_codes(&ctx, &gen).is_err(),
        "missing key must be an error"
    );
    assert!(
        hash_backup_code(&ctx, &hash).is_err(),
        "missing key must be an error"
    );
}

#[test]
fn test_backup_hash() {
    let key = b"k";
    let mut m = <Hmac<Sha256>>::new_from_slice(key).unwrap();
    m.update(b"42:abcd");
    let want = hex::encode(m.finalize().into_bytes());
    assert_eq!(backup_hash(key, 42, "abcd"), want);
    assert!(backup_hash(key, 43, "abcd") != want && backup_hash(key, 42, "abce") != want);
}

#[test]
fn test_check_totp() {
    let _g = lock();
    set_key(TEST_KEY);
    let ctx = MapContext::new();
    let raw = b"12345678901234567890";
    let enc = encrypt_secret(TEST_KEY_ENV, "nisabit", 42, raw).unwrap();
    fn fixed() -> SystemTime {
        UNIX_EPOCH + Duration::from_secs(1_800_000_000)
    }
    NOW.with(|n| n.set(fixed));
    struct Restore;
    impl Drop for Restore {
        fn drop(&mut self) {
            NOW.with(|n| n.set(SystemTime::now));
        }
    }
    let _restore = Restore;
    let step = 1_800_000_000i64 / 30;
    let check = |uid: i64, code: &str, last: i64| -> (bool, i64, Result<(), Box<dyn Error>>) {
        let specs = key_specs(vec![
            lit("user-id", uid),
            lit("secret-enc", enc.clone()),
            lit("code", s(code)),
            lit("last-used-step", last),
            out("failed"),
            out("step"),
        ]);
        let ctx = MapContext::new();
        let err = check_totp(&ctx, &specs);
        let f = get::<bool>(&ctx, "failed").unwrap_or(false);
        let st = get::<i64>(&ctx, "step").unwrap_or(0);
        (f, st, err)
    };
    for off in [-1, 0, 1] {
        let c = totp_code(raw, step + off);
        let (failed, got, err) = check(42, &format!(" {} {}", &c[..3], &c[3..]), 0);
        assert!(
            err.is_ok() && !failed && got == step + off,
            "offset {off}: {failed} {got} {err:?}"
        );
    }
    let (failed, got, _) = check(42, &totp_code(raw, step + 2), 0);
    assert!(failed && got == 0, "codes outside the window must fail");
    assert!(
        check(42, &totp_code(raw, step), step).0,
        "replayed step must fail"
    );
    for bad in ["12a456", "12345", "1234567"] {
        assert!(check(42, bad, 0).0, "code {bad} must fail");
    }
    assert!(
        check(43, &totp_code(raw, step), 0).2.is_err(),
        "another user must not decrypt"
    );
    let all = key_specs(vec![
        lit("user-id", 42i64),
        lit("secret-enc", enc.clone()),
        lit("code", s("000000")),
        lit("last-used-step", 0i64),
    ]);
    missing_inputs(check_totp, &all);
    let mut bad = all.clone();
    bad.push(bad_out("failed"));
    assert!(check_totp(&ctx, &bad).is_err(), "expected output error");
    set_key(&"ab".repeat(32));
    assert!(
        check(42, &totp_code(raw, step), 0).2.is_err(),
        "a different key must not decrypt"
    );
}

#[test]
fn test_decrypt_secret() {
    let _g = lock();
    set_key(TEST_KEY);
    let enc = encrypt_secret(TEST_KEY_ENV, "nisabit", 7, b"raw").unwrap();
    assert_eq!(
        decrypt_secret(TEST_KEY_ENV, "nisabit", 7, &enc).unwrap(),
        b"raw"
    );
    assert!(
        decrypt_secret(TEST_KEY_ENV, "other", 7, &enc).is_err(),
        "another domain"
    );
    let short = format!("v1:{}", STANDARD.encode(b"short"));
    for bad in ["v2:abc", "v1:!!!", &short] {
        assert!(
            decrypt_secret(TEST_KEY_ENV, "nisabit", 7, bad).is_err(),
            "expected error for {bad}"
        );
    }
    set_key("abcd");
    assert!(
        decrypt_secret(TEST_KEY_ENV, "nisabit", 7, &enc).is_err(),
        "short key"
    );
    assert!(
        encrypt_secret(TEST_KEY_ENV, "nisabit", 7, b"raw").is_err(),
        "short key"
    );
}

#[test]
fn test_generate_backup_codes_skips_duplicates() {
    // Go: crypto/rand.Reader를 0 14바이트, 그다음 i(1..=10) 7바이트씩으로 바꾼다.
    let mut stream = vec![0u8; 14];
    for i in 1..=10u8 {
        stream.extend(std::iter::repeat_n(i, 7));
    }
    let mut pos = 0;
    let mut fill = |b: &mut [u8]| {
        b.copy_from_slice(&stream[pos..pos + b.len()]);
        pos += b.len();
    };
    let (codes, hashes) = make_codes(b"k", 1, &mut fill);
    assert!(codes.len() == 10 && hashes.len() == 10, "{codes:?}");
    assert_eq!(codes[0], "aaaaa-aaaaa");
    assert_ne!(codes[1], codes[0]);
}

#[test]
fn test_key_inputs() {
    let ctx = MapContext::new();
    assert!(
        key_inputs(&ctx, &[lit("domain", s("nisabit"))]).is_err(),
        "missing key-env"
    );
    assert!(
        key_inputs(&ctx, &[lit("key-env", s(TEST_KEY_ENV))]).is_err(),
        "missing domain"
    );
    assert_eq!(
        key_inputs(&ctx, &key_specs(vec![])).unwrap(),
        (s(TEST_KEY_ENV), s("nisabit"))
    );
}

#[test]
fn test_master_key() {
    let _g = lock();
    for (name, value, want) in [
        ("valid", format!(" {TEST_KEY} "), Some(TEST_KEY)),
        ("unset", s(""), None),
        ("not hex", s("zz"), None),
        ("short", s("0001"), None),
    ] {
        set_key(&value);
        let got = master_key(TEST_KEY_ENV).ok().map(hex::encode);
        assert_eq!(got.as_deref(), want, "{name}");
    }
}

#[test]
fn test_match_step() {
    let key = b"12345678901234567890";
    for (name, code, cur, last, want) in [
        ("current step", totp_code(key, 100), 100, 0, 100),
        ("previous step", totp_code(key, 99), 100, 0, 99),
        ("next step", totp_code(key, 101), 100, 0, 101),
        ("replayed step", totp_code(key, 99), 100, 99, -1),
        ("outside window", totp_code(key, 97), 100, 0, -1),
        ("wrong code", s("abcdef"), 100, 0, -1),
    ] {
        assert_eq!(match_step(key, &code, cur, last), want, "{name}");
    }
}

#[test]
fn test_new_gcm() {
    let _g = lock();
    set_key("");
    assert!(new_gcm(TEST_KEY_ENV, "nisabit").is_err(), "missing key");
    set_key(TEST_KEY);
    let g = new_gcm(TEST_KEY_ENV, "nisabit").unwrap();
    // Go: NonceSize 12, Overhead 16.
    let sealed = g
        .encrypt(&Nonce::from([0u8; 12]), b"abc".as_slice())
        .unwrap();
    assert_eq!(sealed.len(), 3 + 16);
}

#[test]
fn test_new_totp_secret() {
    let _g = lock();
    set_key(TEST_KEY);
    let ctx = MapContext::new();
    let args = vec![
        lit("user-id", 42i64),
        lit("account-name", s("a@b.c")),
        lit("issuer", s("nisabit")),
    ];
    let mut specs = args.clone();
    specs.extend([out("secret"), out("secret-enc"), out("otpauth-uri")]);
    new_totp_secret(&ctx, &key_specs(specs)).unwrap();
    let secret: String = get(&ctx, "secret").unwrap();
    let enc: String = get(&ctx, "secret-enc").unwrap();
    let uri: String = get(&ctx, "otpauth-uri").unwrap();
    assert!(
        enc.starts_with("v1:") && !enc.contains(&secret),
        "secret must be stored encrypted"
    );
    assert_eq!(
        uri,
        format!("otpauth://totp/nisabit:a@b.c?algorithm=SHA1&digits=6&issuer=nisabit&period=30&secret={secret}")
    );
    assert_eq!(
        b32_decode(&secret).map(|r| r.len()),
        Some(20),
        "secret {secret}"
    );
    let all = key_specs(args.clone());
    missing_inputs(new_totp_secret, &all);
    let zero = key_specs(vec![lit("user-id", 0i64), args[1].clone(), args[2].clone()]);
    assert!(
        new_totp_secret(&ctx, &zero).is_err(),
        "expected error for user id 0"
    );
    for name in ["secret", "secret-enc", "otpauth-uri"] {
        let mut bad = all.clone();
        bad.push(bad_out(name));
        assert!(
            new_totp_secret(&ctx, &bad).is_err(),
            "expected output error for {name}"
        );
    }
    set_key("");
    assert!(
        new_totp_secret(&ctx, &all).is_err(),
        "missing key must be an error"
    );
}

#[test]
fn test_normalize_backup_code() {
    for (input, want) in [
        (" ABCD-EFGH ", "abcdefgh"),
        ("ab cd\tef", "abcdef"),
        ("", ""),
    ] {
        assert_eq!(normalize_backup_code(input), want, "{input:?}");
    }
}

#[test]
fn test_secret_aad() {
    assert_eq!(secret_aad("nisabit", 42), b"nisabit-totp-secret:42");
}

#[test]
fn test_sub_key() {
    let _g = lock();
    set_key("bad");
    assert!(
        sub_key(TEST_KEY_ENV, "nisabit", "totp-secret v1").is_err(),
        "bad master key"
    );
    set_key(TEST_KEY);
    let k = sub_key(TEST_KEY_ENV, "nisabit", "totp-secret v1").unwrap();
    let master = hex::decode(TEST_KEY).unwrap();
    let mut m = <Hmac<Sha256>>::new_from_slice(&master).unwrap();
    m.update(b"nisabit mfa totp-secret v1");
    assert_eq!(k, m.finalize().into_bytes().to_vec());
}

#[test]
fn test_totp_code() {
    let key = b"12345678901234567890";
    for (ts, want) in [
        (59i64, "287082"),
        (1111111109, "081804"),
        (1111111111, "050471"),
        (1234567890, "005924"),
        (2000000000, "279037"),
        (20000000000, "353130"),
    ] {
        assert_eq!(totp_code(key, ts / 30), want, "t={ts}");
    }
}

/// Go에 없는 시험: base32와 URL 이스케이프가 Go 표준 라이브러리와 같은 글을 낸다.
#[test]
fn test_encodings_and_escape() {
    assert_eq!(b32(b"foobar"), "MZXW6YTBOI");
    assert_eq!(lower_b32(&[0u8; 7]), "aaaaaaaaaaaa");
    assert_eq!(path_escape("a b/c;d,e?f:g@h"), "a%20b%2Fc%3Bd%2Ce%3Ff:g@h");
    assert_eq!(query_escape("a b&c=d/é"), "a+b%26c%3Dd%2F%C3%A9");
}
