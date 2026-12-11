use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use regorus::{Engine, Value};
use toulmin::{Context, Spec};

use super::denial_reason::err_ev;
use crate::internal::{to_json, AnyMap};

/// 반박: 사실 `policy`·`input`·`owners`로 OPA `data.authz.allow`를 평가해 참이면 +1.
/// 아니면 -1이고 근거는 원인 오류다.
pub(super) fn policy_allows(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let policy = ctx
        .get("policy")
        .and_then(|v| v.downcast_ref::<String>().cloned())
        .unwrap_or_default();
    if policy.is_empty() {
        return Ok((-1.0, err_ev("authz not initialized".into())));
    }
    if let Some(e) = ctx.get("input-error") {
        if e.is::<Box<dyn Error>>() {
            return Ok((-1.0, Some(e)));
        }
    }
    let allowed = match eval(&policy, ctx.get("input"), ctx.get("owners")) {
        Ok(v) => v,
        Err(e) => return Ok((-1.0, err_ev(format!("OPA eval failed: {e}").into()))),
    };
    if allowed != Some(Value::Bool(true)) {
        return Ok((-1.0, err_ev("forbidden".into())));
    }
    Ok((1.0, None))
}

/// 정책을 올리고 `data.authz.allow`의 첫 결과를 돌려준다. 결과가 없으면 `None`.
fn eval(
    policy: &str,
    input: Option<Rc<dyn Any>>,
    owners: Option<Rc<dyn Any>>,
) -> Result<Option<Value>, Box<dyn Error>> {
    let mut engine = Engine::new();
    engine.add_policy("policy.rego".to_string(), policy.to_string())?;
    let owners = match &owners {
        Some(o) => owners_json(o.as_ref())?,
        None => serde_json::Value::Object(Default::default()),
    };
    let data = serde_json::json!({ "owners": owners });
    engine.add_data(Value::from_json_str(&data.to_string())?)?;
    if let Some(i) = &input {
        engine.set_input(Value::from_json_str(&to_json(i.as_ref())?.to_string())?);
    }
    let rs = engine.eval_query("data.authz.allow".to_string(), false)?;
    Ok(rs
        .result
        .first()
        .and_then(|r| r.expressions.first())
        .map(|e| e.value.clone()))
}

/// `owners`(`HashMap<String, AnyMap>`)를 JSON으로 바꾼다.
fn owners_json(v: &dyn Any) -> Result<serde_json::Value, String> {
    let Some(m) = v.downcast_ref::<HashMap<String, AnyMap>>() else {
        return to_json(v);
    };
    let mut out = serde_json::Map::new();
    for (k, inner) in m {
        out.insert(k.clone(), to_json(inner)?);
    }
    Ok(serde_json::Value::Object(out))
}
