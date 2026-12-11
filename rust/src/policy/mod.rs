//! 접근 정책 판정(Go `policy` 패키지): 인증, 역할, 소유, IP 목록, 헤더, 요청 제한을 toulmin
//! rule로 둔다. Go의 net/http 미들웨어(`Guard`, `GuardDebug`, `ContextFunc`)는 옮기지 않았다.
//!
//! rule의 입력 오류 근거(evidence)는 `Box<dyn Error>`를 담은 `Rc<dyn Any>`다.

// 규약대로 rule 서명을 풀어 쓰므로(`Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`) 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use toulmin::{Func, FuncEntry, Registry};

mod build_policy_context;
mod header_spec;
mod header_spec_name;
mod ip_list_spec;
mod ip_list_spec_name;
mod is_nil_value;
mod owner_spec;
mod owner_spec_name;
mod rate_limiter;
mod request_context;
mod role_spec;
mod role_spec_name;
mod rule_has_header;
mod rule_is_authenticated;
mod rule_is_in_role;
mod rule_is_ip_in_list;
mod rule_is_owner;
mod rule_is_rate_limited;
mod same_ip;
mod scalar_arg;
mod scalar_form;

pub use header_spec::HeaderSpec;
pub use ip_list_spec::IPListSpec;
pub use owner_spec::OwnerSpec;
pub use rate_limiter::RateLimiter;
pub use request_context::RequestContext;
pub use role_spec::RoleSpec;
pub use rule_has_header::has_header;
pub use rule_is_authenticated::is_authenticated;
pub use rule_is_in_role::is_in_role;
pub use rule_is_ip_in_list::is_ip_in_list;
pub use rule_is_owner::is_owner;
pub use rule_is_rate_limited::is_rate_limited;

#[cfg(test)]
mod tests;

/// TANGO 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). 기준 입력 header, role, list는
/// 형 있는 Spec [`HeaderSpec`], [`RoleSpec`], [`IPListSpec`]으로도 받는다. [`is_owner`]와
/// [`is_in_role`]이 견주는 ID·역할은 문자열이나 수이고 값으로 같다(`5i64` = `"5"` = JSON 수 5).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "HasHeader",
            FuncEntry {
                func: Func::Rule(has_header),
                usage: "
in:
  header: string
  headers: map[string]string
",
            },
        ),
        (
            "IsAuthenticated",
            FuncEntry {
                func: Func::Rule(is_authenticated),
                usage: "
in:
  user: any
",
            },
        ),
        (
            "IsIPInList",
            FuncEntry {
                func: Func::Rule(is_ip_in_list),
                usage: "
in:
  list: \"[]string\"
  client-ip: string
",
            },
        ),
        (
            "IsInRole",
            FuncEntry {
                func: Func::Rule(is_in_role),
                usage: "
in:
  user: any
  user-role: any
  role: any
",
            },
        ),
        (
            "IsOwner",
            FuncEntry {
                func: Func::Rule(is_owner),
                usage: "
in:
  user: any
  user-id: any
  resource-owner: any
",
            },
        ),
        (
            "IsRateLimited",
            FuncEntry {
                func: Func::Rule(is_rate_limited),
                usage: "
in:
  rate-limiter: RateLimiter
  client-ip: string
",
            },
        ),
    ]))
});
