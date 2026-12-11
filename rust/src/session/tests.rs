use std::error::Error;
use std::sync::{Arc, Mutex, MutexGuard};
use std::time::Duration;

use serde_json::{json, Value};
use toulmin::{Context, MapContext};

use super::default_model::DEFAULT_MODEL;
use super::memory_session::MemorySession;
use super::require_model::require_model;
use super::*;
use crate::errors::ServiceError;
use crate::internal::testutil::{lit, out};

/// 패키지 기본 모델을 건드리는 시험을 차례로 돌린다.
static GLOBAL: Mutex<()> = Mutex::new(());

fn lock() -> MutexGuard<'static, ()> {
    GLOBAL.lock().unwrap_or_else(|e| e.into_inner())
}

const MIN: Duration = Duration::from_secs(60);

/// get만 실패하는 모델(Go `errModel`).
struct ErrModel;

impl SessionModel for ErrModel {
    fn set(&self, _: &str, _: &Value, _: Duration) -> Result<(), Box<dyn Error>> {
        unimplemented!()
    }
    fn get(&self, _: &str) -> Result<Option<Value>, Box<dyn Error>> {
        Err("session down".into())
    }
    fn delete(&self, _: &str) -> Result<(), Box<dyn Error>> {
        unimplemented!()
    }
}

fn s(v: &str) -> Value {
    Value::String(v.into())
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/session"))
        .unwrap();
}

#[test]
fn test_init() {
    let _g = lock();
    let m = new_memory_session();
    init(Some(m.clone()));
    assert!(Arc::ptr_eq(
        DEFAULT_MODEL.read().unwrap().as_ref().unwrap(),
        &m
    ));
}

#[test]
fn test_delete() {
    let _g = lock();
    let m = new_memory_session();
    init(Some(m.clone()));
    m.set("k", &s("v"), MIN).unwrap();
    let ctx = MapContext::new();
    delete(&ctx, &[lit("key", "k".to_string())]).unwrap();
    assert!(m.get("k").unwrap().is_none(), "still stored");
    assert!(delete(&ctx, &[]).is_err(), "expected missing key error");
    init(None);
    assert!(
        delete(&ctx, &[lit("key", "k".to_string())]).is_err(),
        "before Init: want error"
    );
}

#[test]
fn test_get() {
    let _g = lock();
    let m = new_memory_session();
    init(Some(m.clone()));
    m.set("live", &s("v"), MIN).unwrap();
    m.set("blank", &s(""), MIN).unwrap();
    m.set("old", &s("v"), Duration::ZERO).unwrap();
    m.set("obj", &json!({"a": 1}), MIN).unwrap();
    for (key, want) in [
        ("live", Some("v")),
        ("blank", Some("")),
        ("old", None),
        ("none", None),
    ] {
        let ctx = MapContext::new();
        let res = get(
            &ctx,
            &[lit("key", key.to_string()), out("value", &["stored"])],
        );
        match &res {
            Ok(()) => assert!(want.is_some(), "{key}: want not_found"),
            Err(e) => {
                let se = e.downcast_ref::<ServiceError>().expect("ServiceError");
                assert!(
                    want.is_none() && se.status == 404 && se.code == "not_found",
                    "{key}: {se:?}"
                );
            }
        }
        let got = ctx
            .get("stored")
            .map(|v| v.downcast_ref::<String>().unwrap().clone());
        assert_eq!(got.as_deref(), want, "{key}");
    }
    let ctx = MapContext::new();
    let key = || lit("key", "live".to_string());
    assert!(
        get(&ctx, &[out("value", &["stored"])]).is_err(),
        "expected missing key error"
    );
    assert!(
        get(
            &ctx,
            &[lit("key", "obj".to_string()), out("value", &["stored"])]
        )
        .is_err(),
        "non-string stored value: want decode error"
    );
    init(Some(Arc::new(ErrModel)));
    assert!(
        get(&ctx, &[key(), out("value", &["stored"])]).is_err(),
        "expected model error"
    );
    init(None);
    assert!(
        get(&ctx, &[key(), out("value", &["stored"])]).is_err(),
        "before Init: want error"
    );
}

#[test]
fn test_set() {
    let _g = lock();
    init(Some(new_memory_session()));
    let ctx = MapContext::new();
    let key = || lit("key", "k".to_string());
    let value = || lit("value", "v".to_string());
    let ttl = || lit("ttl", 60i64);
    set(&ctx, &[key(), value(), ttl()]).unwrap();
    assert_eq!(require_model().unwrap().get("k").unwrap(), Some(s("v")));
    for specs in [
        vec![value(), ttl()],
        vec![key(), ttl()],
        vec![key(), value()],
    ] {
        assert!(set(&ctx, &specs).is_err());
    }
    init(None);
    assert!(
        set(&ctx, &[key(), value(), ttl()]).is_err(),
        "before Init: want error"
    );
}

#[test]
fn test_require_model() {
    let _g = lock();
    init(None);
    assert!(require_model().is_err(), "expected error before Init");
    let m = new_memory_session();
    init(Some(m.clone()));
    assert!(Arc::ptr_eq(&require_model().unwrap(), &m));
}

#[test]
fn test_memory_session_delete() {
    let m = new_memory_session();
    m.set("k", &s("v"), MIN).unwrap();
    m.delete("k").unwrap();
    assert!(m.get("k").unwrap().is_none());
    m.delete("none").unwrap();
}

#[test]
fn test_memory_session_get() {
    let m = new_memory_session();
    m.set("live", &s("v"), MIN).unwrap();
    m.set("blank", &s(""), MIN).unwrap();
    m.set("old", &s("v"), Duration::ZERO).unwrap();
    assert_eq!(m.get("live").unwrap(), Some(s("v")));
    assert_eq!(m.get("blank").unwrap(), Some(s("")));
    assert_eq!(m.get("old").unwrap(), None);
    assert_eq!(m.get("none").unwrap(), None);
}

#[test]
fn test_memory_session_set() {
    let m = MemorySession::default();
    m.set("k", &json!({"a": 1}), MIN).unwrap();
    assert_eq!(m.store.read().unwrap()["k"].value, r#"{"a":1}"#);
    assert_eq!(m.get("k").unwrap().unwrap()["a"], json!(1));
}

#[test]
fn test_new_memory_session() {
    assert!(new_memory_session().get("none").unwrap().is_none());
}

#[test]
fn test_memory_session_expiry() {
    let c = new_memory_session();
    c.set("k2", &s("data"), Duration::from_millis(1)).unwrap();
    std::thread::sleep(Duration::from_millis(5));
    assert!(
        c.get("k2").unwrap().is_none(),
        "expected not found after expiry"
    );
}

#[test]
fn test_memory_session_set_get_delete() {
    let c = new_memory_session();
    c.set("k1", &s("hello"), Duration::from_secs(10)).unwrap();
    assert_eq!(c.get("k1").unwrap(), Some(s("hello")));
    c.delete("k1").unwrap();
    assert!(
        c.get("k1").unwrap().is_none(),
        "expected not found after delete"
    );
}

#[test]
fn test_memory_session_set_overwrite() {
    let c = new_memory_session();
    c.set("k3", &s("v1"), Duration::from_secs(10)).unwrap();
    c.set("k3", &s("v2"), Duration::from_secs(10)).unwrap();
    assert_eq!(c.get("k3").unwrap(), Some(s("v2")));
}

#[test]
fn test_memory_session_struct_value() {
    let s = new_memory_session();
    let data = json!({"user": "alice", "role": "admin"});
    s.set("k4", &data, Duration::from_secs(10)).unwrap();
    let val = s.get("k4").unwrap().unwrap();
    assert!(val["user"] == "alice" && val["role"] == "admin", "{val}");
}
