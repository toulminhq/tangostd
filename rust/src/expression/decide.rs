use std::any::Any;
use std::rc::Rc;

use super::compare::compare;
use crate::internal::{fact_rc, fmt_v};

/// `op`을 (`lhs`, `ok`)와 `rhs`에 적용하고, `negate`면 결과를 뒤집어(tangdown의 not: 증거는 그대로)
/// +1 또는 -1과 tangdown Compare 증거 같은 `tangine::Fact`를 돌려준다(Go `decide`): `where`는 입력
/// 이름 "value", `expected`는 "<op>" 또는 "<op> <rhs>", `actual`은 `lhs`(값이 없으면 nil).
pub(super) fn decide(
    op: &str,
    lhs: &Rc<dyn Any>,
    ok: bool,
    rhs: &Rc<dyn Any>,
    has_rhs: bool,
    negate: bool,
) -> (f64, Option<Rc<dyn Any>>) {
    let b = compare(op, lhs.as_ref(), ok, rhs.as_ref()) != negate;
    let expected = if has_rhs {
        format!("{op} {}", fmt_v(rhs.as_ref()))
    } else {
        op.to_string()
    };
    let actual: Rc<dyn Any> = if ok { lhs.clone() } else { Rc::new(()) };
    let fact = fact_rc(Rc::new("value".to_string()), Rc::new(expected), actual);
    (if b { 1.0 } else { -1.0 }, fact)
}
