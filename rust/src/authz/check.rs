use std::any::Any;
use std::error::Error;
use std::panic::{catch_unwind, AssertUnwindSafe};
use std::rc::Rc;

use toulmin::{Context, EvalOption, MapContext, Spec};

use super::authz_graph::AUTHZ_GRAPH;
use super::check_input::check_input;
use super::denial_reason::{denial_reason, err_ev};
use super::init::global_policy;

/// 입력 검증 후에만 초기화 때 등록된 함수에 원래 맥락과 기준을 전달한다.
/// 읽기 잠금은 함수 호출 전에 놓는다.
fn judge(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let policy = global_policy().ok_or("authz not initialized")?;
    check_input(ctx, specs)?;
    catch_unwind(AssertUnwindSafe(|| policy(ctx, specs))).map_err(|_| "authz host rule panicked")?
}

/// 호스트의 명시적 허용 외에는 거부하고 오류 근거를 반환한다.
/// `DISABLE_AUTHZ=1`은 입력 검사와 호스트 함수 호출을 모두 건너뛴다.
pub fn check(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let facts = MapContext::new();
    let disabled = std::env::var("DISABLE_AUTHZ").is_ok_and(|v| v == "1");
    facts.set("disabled", Rc::new(disabled));
    if !disabled {
        match judge(ctx, specs) {
            Ok((_, Some(ev))) if ev.is::<Box<dyn Error>>() => facts.set("policy-error", ev),
            Ok((v, _)) => facts.set("policy-verdict", Rc::new(v)),
            Err(e) => facts.set("policy-error", Rc::new(e)),
        }
    }
    let opt = EvalOption {
        trace: true,
        ..Default::default()
    };
    let results = match AUTHZ_GRAPH.with(|g| g.borrow().evaluate_ref(&facts, Some(&opt))) {
        Ok(r) => r,
        Err(e) => return Ok((-1.0, err_ev(Box::new(e)))),
    };
    match results.first() {
        Some(r) if r.verdict <= 0.0 => Ok((1.0, None)),
        Some(r) => Ok((-1.0, Some(denial_reason(&r.trace)))),
        None => Ok((-1.0, Some(denial_reason(&[])))),
    }
}
