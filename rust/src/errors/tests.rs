use std::any::Any;
use std::rc::Rc;

use tangine::MapContext;

use std::error::Error;

use super::*;
use crate::internal::testutil::lit;
use crate::internal::AnyMap;

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/errors"))
        .unwrap();
}

#[test]
fn test_response() {
    let ctx = MapContext::new();
    let err = response(
        &ctx,
        &[
            lit("code", 403i64),
            lit("message", "exam_close".to_string()),
        ],
    )
    .unwrap_err();
    let se = err.downcast_ref::<ServiceError>().expect("ServiceError");
    assert!(se.status == 403 && se.message == "exam_close", "{se:?}");
    let err = response(&ctx, &[]).unwrap_err();
    assert!(
        err.downcast_ref::<ServiceError>().is_none(),
        "missing code: {err}"
    );
    let err = response(&ctx, &[lit("code", 400i64)]).unwrap_err();
    assert!(!err.to_string().is_empty());
}

#[test]
fn test_service_error_unwrap() {
    let e = ServiceError {
        cause: Some("root cause".into()),
        ..Default::default()
    };
    assert_eq!(e.source().unwrap().to_string(), "root cause");
    assert!(ServiceError::default().source().is_none());
}

#[test]
fn test_new_populates_fields() {
    let e = new(402, "credit_insufficient", "Insufficient credits");
    assert!(
        e.status == 402 && e.code == "credit_insufficient" && e.message == "Insufficient credits"
    );
    assert!(e.cause.is_none() && e.details.is_none());
    assert_eq!(e.to_string(), "Insufficient credits");
}

#[test]
fn test_with_details_attaches() {
    let e = new(400, "bad_request", "Bad request");
    let d: AnyMap = [(
        "email".to_string(),
        Rc::new(vec!["required".to_string()]) as Rc<dyn Any>,
    )]
    .into();
    let e = with_details(Some(e), d).unwrap();
    assert!(e.details.unwrap().contains_key("email"));
}

#[test]
fn test_with_details_nil_safe() {
    assert!(with_details(None, AnyMap::new()).is_none());
}

#[test]
fn test_wrap_preserves_cause() {
    let e = wrap(500, "internal_error", "Internal error", "root cause".into());
    assert_eq!(e.source().unwrap().to_string(), "root cause");
}
