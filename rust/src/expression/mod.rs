//! tango 조건을 toulmin rule로 판정한다(Go `expression` 패키지): 비었는지, 같은지, 목록에
//! 있는지, 수의 크기, bool. 모든 rule은 +1·-1과 `toulmin::Fact` 증거를 돌려주고 오류를 내지
//! 않는다.

// 규약대로 rule 서명을 풀어 쓰므로 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use toulmin::{Func, FuncEntry, Registry};

mod compare;
mod compare_numeric;
mod contains_equal;
mod contains_string;
mod decide;
mod equals;
mod equals_ignore_case;
mod in_comma_list;
mod is_at_least;
mod is_at_most;
mod is_empty;
mod is_empty_value;
mod is_greater_than;
mod is_in;
mod is_less_than;
mod is_member;
mod is_nil;
mod is_not_at_least;
mod is_not_at_most;
mod is_not_empty;
mod is_not_greater_than;
mod is_not_in;
mod is_not_less_than;
mod is_not_true;
mod is_true;
mod judge;
mod not_equals;
mod not_equals_ignore_case;
mod numbers;
mod numeric_op;

pub use equals::equals;
pub use equals_ignore_case::equals_ignore_case;
pub use is_at_least::is_at_least;
pub use is_at_most::is_at_most;
pub use is_empty::is_empty;
pub use is_greater_than::is_greater_than;
pub use is_in::is_in;
pub use is_less_than::is_less_than;
pub use is_not_at_least::is_not_at_least;
pub use is_not_at_most::is_not_at_most;
pub use is_not_empty::is_not_empty;
pub use is_not_greater_than::is_not_greater_than;
pub use is_not_in::is_not_in;
pub use is_not_less_than::is_not_less_than;
pub use is_not_true::is_not_true;
pub use is_true::is_true;
pub use not_equals::not_equals;
pub use not_equals_ignore_case::not_equals_ignore_case;

#[cfg(test)]
mod tests;

/// TANGO 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "Equals",
            FuncEntry {
                func: Func::Rule(equals),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "EqualsIgnoreCase",
            FuncEntry {
                func: Func::Rule(equals_ignore_case),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsAtLeast",
            FuncEntry {
                func: Func::Rule(is_at_least),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsAtMost",
            FuncEntry {
                func: Func::Rule(is_at_most),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsEmpty",
            FuncEntry {
                func: Func::Rule(is_empty),
                usage: "
in:
  value: any
",
            },
        ),
        (
            "IsGreaterThan",
            FuncEntry {
                func: Func::Rule(is_greater_than),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsIn",
            FuncEntry {
                func: Func::Rule(is_in),
                usage: "
in:
  value: any
  list: any
",
            },
        ),
        (
            "IsLessThan",
            FuncEntry {
                func: Func::Rule(is_less_than),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsNotAtLeast",
            FuncEntry {
                func: Func::Rule(is_not_at_least),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsNotAtMost",
            FuncEntry {
                func: Func::Rule(is_not_at_most),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsNotEmpty",
            FuncEntry {
                func: Func::Rule(is_not_empty),
                usage: "
in:
  value: any
",
            },
        ),
        (
            "IsNotGreaterThan",
            FuncEntry {
                func: Func::Rule(is_not_greater_than),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsNotIn",
            FuncEntry {
                func: Func::Rule(is_not_in),
                usage: "
in:
  value: any
  list: any
",
            },
        ),
        (
            "IsNotLessThan",
            FuncEntry {
                func: Func::Rule(is_not_less_than),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "IsNotTrue",
            FuncEntry {
                func: Func::Rule(is_not_true),
                usage: "
in:
  value: any
",
            },
        ),
        (
            "IsTrue",
            FuncEntry {
                func: Func::Rule(is_true),
                usage: "
in:
  value: any
",
            },
        ),
        (
            "NotEquals",
            FuncEntry {
                func: Func::Rule(not_equals),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
        (
            "NotEqualsIgnoreCase",
            FuncEntry {
                func: Func::Rule(not_equals_ignore_case),
                usage: "
in:
  value: any
  target: any
",
            },
        ),
    ]))
});
