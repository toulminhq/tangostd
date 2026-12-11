use std::env;
use std::panic;

use super::*;

// 시험마다 서로 다른 키를 써서 병렬로 돌아도 겹치지 않는다.

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/config"))
        .unwrap();
}

#[test]
fn test_get_env() {
    env::set_var("TEST_CONFIG_GET_ENV", "hello");
    assert_eq!(get("TEST_CONFIG_GET_ENV"), "hello", "set");
    assert_eq!(get("TEST_CONFIG_GET_ENV_UNSET"), "", "unset");
    env::remove_var("TEST_CONFIG_GET_ENV");
}

#[test]
fn test_must_get_env() {
    env::set_var("TEST_CONFIG_MUST_ENV", "value");
    assert_eq!(must_get("TEST_CONFIG_MUST_ENV"), "value");
    env::set_var("TEST_CONFIG_MUST_ENV", "");
    let r = panic::catch_unwind(|| must_get("TEST_CONFIG_MUST_ENV"));
    env::remove_var("TEST_CONFIG_MUST_ENV");
    assert!(r.is_err(), "expected panic");
}

#[test]
fn test_get_empty() {
    env::remove_var("TEST_CONFIG_MISSING");
    assert_eq!(get("TEST_CONFIG_MISSING"), "");
}

#[test]
fn test_get() {
    env::set_var("TEST_CONFIG_KEY", "hello");
    assert_eq!(get("TEST_CONFIG_KEY"), "hello");
    env::remove_var("TEST_CONFIG_KEY");
}

#[test]
#[should_panic(expected = "required env var not set: TEST_CONFIG_PANIC")]
fn test_must_get_panics() {
    env::remove_var("TEST_CONFIG_PANIC");
    must_get("TEST_CONFIG_PANIC");
}

#[test]
fn test_must_get() {
    env::set_var("TEST_CONFIG_MUST", "value");
    assert_eq!(must_get("TEST_CONFIG_MUST"), "value");
    env::remove_var("TEST_CONFIG_MUST");
}
