use std::error::Error;
use std::sync::RwLock;
use tangine::RuleFn;

use super::ownership_mapping::OwnershipMapping;

/// 설정 교체 시 이전 인가 함수와 새 소유권 목록이 한 상태에 섞이지 않게 한다.
pub(super) static CONFIG: RwLock<(Option<RuleFn>, Vec<OwnershipMapping>)> =
    RwLock::new((None, Vec::new()));

pub(super) fn global_policy() -> Option<RuleFn> {
    CONFIG.read().unwrap_or_else(|e| e.into_inner()).0
}

/// 신뢰하는 호스트의 인가 함수를 등록한다. 누락된 함수는 기존 설정도 무효화한다.
/// `DISABLE_AUTHZ=1`이면 함수를 등록하지 않아도 초기화할 수 있다.
pub fn init(
    policy: Option<RuleFn>,
    ownerships: Vec<OwnershipMapping>,
) -> Result<(), Box<dyn Error>> {
    let disabled = std::env::var("DISABLE_AUTHZ").is_ok_and(|v| v == "1");
    *CONFIG.write().unwrap_or_else(|e| e.into_inner()) = (policy, ownerships);
    if policy.is_none() && !disabled {
        return Err("authz policy is required".into());
    }
    Ok(())
}
