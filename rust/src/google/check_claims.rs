use std::any::Any;
use std::error::Error;
use std::rc::Rc;
use std::time::{SystemTime, UNIX_EPOCH};

use toulmin::{Context, EvalOption, MapContext};

use super::claim::claim;
use super::claims_graph::CLAIMS_GRAPH;
use super::first_rebuttal::first_rebuttal;
use super::identity_parts::identity_parts;
use crate::internal::AnyMap;

/// tokeninfo 클레임을 client_id(비면 모두 거절, 닫힌 쪽으로 실패)에 대해 claims 그래프로
/// 검사한다(Go `checkClaims`): aud가 client_id와 같고, iss가 https:// 있든 없든
/// accounts.google.com이고, exp(Unix 초)가 미래이고, email_verified가 정확히 "true"이고,
/// sub가 비지 않고 email에 local part와 도메인이 있으며 둘 다 255바이트 이하. 거절은 그
/// 순서로 처음 실패한 검사다. sub, 소문자 email, display-name(name의 앞뒤 공백을 떼고, 없으면
/// email의 local part, 100자로 자름)을 돌려준다.
pub(super) fn check_claims(info: &AnyMap, client_id: &str) -> Result<AnyMap, Box<dyn Error>> {
    if client_id.is_empty() {
        return Err("google: client id is not configured".into());
    }
    let now = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map_or(0, |d| d.as_secs() as i64);
    let ctx: Rc<dyn Context> = Rc::new(MapContext::new());
    ctx.set("tokeninfo", Rc::new(info.clone()));
    ctx.set("client-id", Rc::new(client_id.to_string()));
    ctx.set("now", Rc::new(now));
    let option = EvalOption {
        trace: true,
        ..Default::default()
    };
    let results = CLAIMS_GRAPH.with(|g| g.borrow().evaluate(&ctx, Some(&option)))?;
    match results.first() {
        Some(r) if r.verdict > 0.0 => {}
        Some(r) => return Err(first_rebuttal(&r.trace)),
        None => return Err(first_rebuttal(&[])),
    }
    let (sub, email, at, _) = identity_parts(&claim(info, "sub"), &claim(info, "email"));
    let mut name = claim(info, "name").trim().to_string();
    if name.is_empty() {
        name = email[..at.unwrap_or(0)].to_string();
    }
    if name.chars().count() > 100 {
        name = name.chars().take(100).collect();
    }
    let s = |v: String| -> Rc<dyn Any> { Rc::new(v) };
    Ok(AnyMap::from([
        ("sub".to_string(), s(sub)),
        ("email".to_string(), s(email)),
        ("display-name".to_string(), s(name)),
    ]))
}
