use std::any::Any;
use std::rc::Rc;
use std::time::{SystemTime, UNIX_EPOCH};

use aes_gcm::aead::Aead;
use aes_gcm::{Aes256Gcm, KeyInit};
use base64::engine::general_purpose::STANDARD;
use base64::Engine;
use totp_rs::{Builder, Secret};
use tangine::{MapContext, OutSpec, Spec};

use super::*;
use crate::internal::testutil::{at, get, lit, out};

const KEY: &str = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/crypto"))
        .unwrap();
}

fn seal_zero_nonce(plaintext: &[u8]) -> Vec<u8> {
    let kb = hex::decode(KEY).unwrap();
    let gcm = Aes256Gcm::new_from_slice(&kb).unwrap();
    let nonce = [0u8; 12];
    let mut v = nonce.to_vec();
    v.extend(gcm.encrypt((&nonce).into(), plaintext).unwrap());
    v
}

#[test]
fn test_decrypt() {
    let good = STANDARD.encode(seal_zero_nonce(b"secret"));
    let ctx = MapContext::new();
    decrypt(
        &ctx,
        &[
            lit("ciphertext", good.clone()),
            lit("key", KEY.to_string()),
            out("plaintext", &["p"]),
        ],
    )
    .unwrap();
    assert_eq!(get::<String>(&ctx, "p").unwrap(), "secret");

    let short = STANDARD.encode(b"abc");
    let mut t = seal_zero_nonce(b"secret");
    t.push(0);
    let tampered = STANDARD.encode(t);
    let cases: Vec<(Option<&str>, Option<&str>)> = vec![
        (None, Some(KEY)),
        (Some(&good), None),
        (Some("!!!"), Some(KEY)),
        (Some(&good), Some("zz")),
        (Some(&good), Some("0011")),
        (Some(&short), Some(KEY)),
        (Some(&tampered), Some(KEY)),
    ];
    for (i, (c, k)) in cases.into_iter().enumerate() {
        let mut s: Vec<Rc<dyn Spec>> = vec![];
        if let Some(c) = c {
            s.push(lit("ciphertext", c.to_string()));
        }
        if let Some(k) = k {
            s.push(lit("key", k.to_string()));
        }
        assert!(decrypt(&ctx, &s).is_err(), "case {i}: want error");
    }
}

// Go의 마지막 경우(crypto/rand.Reader를 빈 리더로 바꿔 넌스 읽기 실패)는 Rust에서 OS 난수원을
// 바꿀 수 없어 옮기지 않았다.
#[test]
fn test_encrypt() {
    let ctx = MapContext::new();
    encrypt(
        &ctx,
        &[
            lit("plaintext", "hello".to_string()),
            lit("key", KEY.to_string()),
            out("ciphertext", &["c"]),
        ],
    )
    .unwrap();
    assert!(!get::<String>(&ctx, "c").unwrap().is_empty());
    decrypt(
        &ctx,
        &[
            at("ciphertext", &["c"]),
            lit("key", KEY.to_string()),
            out("plaintext", &["p"]),
        ],
    )
    .unwrap();
    assert_eq!(get::<String>(&ctx, "p").unwrap(), "hello", "round trip");

    let x = || lit("plaintext", "x".to_string());
    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![x()],
        vec![x(), lit("key", "zz".to_string())],
        vec![x(), lit("key", "0011".to_string())],
    ];
    for (i, s) in bad.iter().enumerate() {
        assert!(encrypt(&ctx, s).is_err(), "case {i}: want error");
    }
}

/// Go처럼 16·24바이트 키도 받는다.
#[test]
fn test_encrypt_key_sizes() {
    for n in [16, 24, 32] {
        let key = "ab".repeat(n);
        let ctx = MapContext::new();
        encrypt(
            &ctx,
            &[
                lit("plaintext", "hi".to_string()),
                lit("key", key.clone()),
                out("ciphertext", &["c"]),
            ],
        )
        .unwrap();
        decrypt(
            &ctx,
            &[
                at("ciphertext", &["c"]),
                lit("key", key),
                out("plaintext", &["p"]),
            ],
        )
        .unwrap();
        assert_eq!(get::<String>(&ctx, "p").unwrap(), "hi", "{n}-byte key");
    }
}

#[test]
fn test_generate_otp() {
    let ctx = MapContext::new();
    let issuer = || lit("issuer", "ACME".to_string());
    let account = || lit("account-name", "user@example.com".to_string());
    generate_otp(
        &ctx,
        &[
            issuer(),
            account(),
            out("secret", &["s"]),
            out("url", &["u"]),
        ],
    )
    .unwrap();
    let s = get::<String>(&ctx, "s").unwrap();
    let u = get::<String>(&ctx, "u").unwrap();
    assert!(
        !s.is_empty() && u.starts_with("otpauth://totp/"),
        "generate: {s} {u}"
    );
    assert_eq!(
        u,
        format!("otpauth://totp/ACME:user@example.com?algorithm=SHA1&digits=6&issuer=ACME&period=30&secret={s}")
    );
    assert_eq!(s.len(), 32, "20 bytes in base32 without padding");

    let no_path: Rc<dyn Spec> = Rc::new(OutSpec {
        name: "secret".into(),
        path: vec![],
    });
    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![issuer()],
        vec![lit("issuer", String::new()), account()],
        vec![issuer(), account(), no_path],
    ];
    for (i, sp) in bad.iter().enumerate() {
        assert!(generate_otp(&ctx, sp).is_err(), "case {i}: want error");
    }
}

#[test]
fn test_verify_otp() {
    const SECRET: &str = "JBSWY3DPEHPK3PXP";
    let key = Secret::try_from_base32(SECRET).unwrap();
    let now = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_secs();
    let code = Builder::new()
        .with_secret(key)
        .build_noncompliant()
        .generate(now)
        .to_string();
    let ctx = MapContext::new();
    let sec = || lit("secret", SECRET.to_string());
    let (v, ev) = verify_otp(&ctx, &[lit("code", code.clone()), sec()]).unwrap();
    assert!(v == 1.0 && ev.is_none(), "valid: {v}");

    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![lit("code", code)],
        vec![lit("code", "abcdef".to_string()), sec()],
    ];
    for (i, s) in bad.iter().enumerate() {
        let (v, ev) = verify_otp(&ctx, s).unwrap();
        assert!(v == -1.0 && ev.is_some(), "case {i}: {v}");
    }
    let (_, ev) = verify_otp(&ctx, &bad[2]).unwrap();
    let ev: Rc<dyn Any> = ev.unwrap();
    assert_eq!(ev.downcast_ref::<String>().unwrap(), "invalid OTP code");
}

#[test]
fn test_hash_token() {
    let ctx = MapContext::new();
    hash_token(
        &ctx,
        &[lit("token", "abc".to_string()), out("hash", &["h"])],
    )
    .unwrap();
    assert_eq!(
        get::<String>(&ctx, "h").unwrap(),
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
    );
    assert!(
        hash_token(&ctx, &[]).is_err(),
        "expected missing token error"
    );
}
