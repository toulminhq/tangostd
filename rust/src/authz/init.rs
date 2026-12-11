use std::error::Error;
use std::sync::RwLock;

use super::ownership_mapping::OwnershipMapping;

/// 읽어 둔 Rego 정책 원문. 비었으면 초기화 전이다.
pub(super) static GLOBAL_POLICY: RwLock<String> = RwLock::new(String::new());
/// [`init`]이 받은 ownership 매핑.
pub(super) static GLOBAL_OWNERSHIPS: RwLock<Vec<OwnershipMapping>> = RwLock::new(Vec::new());

pub(super) fn global_policy() -> String {
    GLOBAL_POLICY
        .read()
        .unwrap_or_else(|e| e.into_inner())
        .clone()
}

/// 전역 인가 상태를 초기화한다. `ownerships`를 저장하고, `policy_path`(비었으면
/// `OPA_POLICY_PATH` 환경 변수)의 Rego 정책을 읽어 둔다. `DISABLE_AUTHZ=1`이면 정책을
/// 읽지 않는다. DB에 접근하지 않는다.
pub fn init(policy_path: &str, ownerships: Vec<OwnershipMapping>) -> Result<(), Box<dyn Error>> {
    *GLOBAL_OWNERSHIPS.write().unwrap_or_else(|e| e.into_inner()) = ownerships;
    if std::env::var("DISABLE_AUTHZ").is_ok_and(|v| v == "1") {
        return Ok(());
    }
    let path = if policy_path.is_empty() {
        std::env::var("OPA_POLICY_PATH").unwrap_or_default()
    } else {
        policy_path.to_string()
    };
    if path.is_empty() {
        return Err("OPA policy path is required (pass argument or set OPA_POLICY_PATH; set DISABLE_AUTHZ=1 to skip)".into());
    }
    let data =
        std::fs::read_to_string(&path).map_err(|e| format!("read OPA policy {path}: {e}"))?;
    *GLOBAL_POLICY.write().unwrap_or_else(|e| e.into_inner()) = data;
    Ok(())
}
