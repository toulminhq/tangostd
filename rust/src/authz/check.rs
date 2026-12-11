use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, EvalOption, MapContext, Spec};

use super::authz_graph::AUTHZ_GRAPH;
use super::check_input::check_input;
use super::denial_reason::{denial_reason, err_ev};
use super::init::global_policy;

/// 인가 rule. [`init`](super::init)이 읽은 정책으로 OPA 질의 `data.authz.allow`를 평가해
/// 허용이면 +1, 아니면 -1이다. -1의 근거는 원인 오류(`Box<dyn Error>`), +1의 근거는 없다.
///
/// 입력: `action`(필수), `resource`(필수), `resource-id`, `claim`(→ `input.claims`, 없으면 빈
/// map), `owners`(→ `data.owners`, 없으면 빈 map). `DISABLE_AUTHZ=1`이면 언제나 +1이다.
pub fn check(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let facts = MapContext::new();
    let disabled = std::env::var("DISABLE_AUTHZ").is_ok_and(|v| v == "1");
    facts.set("disabled", Rc::new(disabled));
    facts.set("policy", Rc::new(global_policy()));
    match check_input(ctx, specs) {
        Ok((input, owners)) => {
            facts.set("input", Rc::new(input));
            facts.set("owners", Rc::new(owners));
        }
        Err(e) => facts.set("input-error", Rc::new(e)),
    }
    let facts: Rc<dyn Context> = Rc::new(facts);
    let opt = EvalOption {
        trace: true,
        ..Default::default()
    };
    let results = match AUTHZ_GRAPH.with(|g| g.borrow().evaluate(&facts, Some(&opt))) {
        Ok(r) => r,
        Err(e) => return Ok((-1.0, err_ev(Box::new(e)))),
    };
    match results.first() {
        Some(r) if r.verdict <= 0.0 => Ok((1.0, None)),
        Some(r) => Ok((-1.0, Some(denial_reason(&r.trace)))),
        None => Ok((-1.0, Some(denial_reason(&[])))),
    }
}
