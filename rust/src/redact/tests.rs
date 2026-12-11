use std::any::Any;
use std::collections::HashMap;
use std::rc::Rc;

use super::*;

fn attr(k: &str, v: &str) -> (String, Rc<dyn Any>) {
    (k.to_string(), Rc::new(v.to_string()))
}

fn value(a: &(String, Rc<dyn Any>)) -> String {
    a.1.downcast_ref::<String>().cloned().unwrap_or_default()
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/redact"))
        .unwrap();
}

#[test]
fn test_default_keys_kebab() {
    let f = replace_attr(DEFAULT_KEYS.clone());
    for k in [
        "refresh-token",
        "Access-Token",
        "password-hash",
        "secret-enc",
        "id-token",
        "id_token",
        "client_secret",
        "Cookie",
        "Set-Cookie",
        "private-key",
    ] {
        assert_eq!(value(&f(&[], attr(k, "v"))), REDACTED, "{k} not redacted");
    }
    for k in ["user-id", "email", "op"] {
        assert_eq!(value(&f(&[], attr(k, "v"))), "v", "{k} redacted");
    }
}

#[test]
fn test_replace_attr_custom_key() {
    let f = replace_attr(HashMap::from([("national_id".to_string(), true)]));
    assert_eq!(value(&f(&[], attr("national_id", "123-45-6789"))), REDACTED);
    assert_eq!(
        value(&f(&[], attr("password", "x"))),
        "x",
        "password masked with custom map"
    );
}

#[test]
fn test_replace_attr_preserves_non_sensitive() {
    let f = replace_attr(DEFAULT_KEYS.clone());
    let got = f(&[], attr("op", "Login"));
    assert_eq!(got.0, "op");
    assert_eq!(value(&got), "Login");
}

#[test]
fn test_replace_attr_masks_sensitive_key() {
    let f = replace_attr(DEFAULT_KEYS.clone());
    assert_eq!(value(&f(&[], attr("password", "plaintext"))), REDACTED);
}

#[test]
fn test_replace_attr_masks_uppercase_key() {
    let f = replace_attr(DEFAULT_KEYS.clone());
    let got = f(&[], attr("Authorization", "Bearer xxx"));
    assert_eq!(got.0, "Authorization", "key kept");
    assert_eq!(value(&got), REDACTED);
}
