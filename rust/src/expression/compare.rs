use std::any::Any;

use super::compare_numeric::compare_numeric;
use super::is_empty_value::is_empty_value;
use super::is_member::is_member;
use super::is_nil::is_nil;
use crate::internal::fmt_v;

/// tangdown 비교 연산자를 적용한다(Go `compare`): 양쪽을 Go `%v` 문자열 꼴로 비교하고, 값이 없는
/// lhs(`ok`=false)는 "is empty"만 만족한다. nil 쪽은 비어 있고 아무것과도 같지 않다(다른 nil과도).
/// 그래서 없는 owner가 없는 user와 같지 않고 문자열 "<nil>"이 nil과 같지 않다. 빈 목록·맵도
/// 비어 있다. "equals ignoring case"는 tangdown 연산자가 아니라 대소문자를 접는 "equals"다
/// (`equals_ignore_case`). 모르는 연산자는 false.
pub(super) fn compare(op: &str, lhs: &dyn Any, ok: bool, rhs: &dyn Any) -> bool {
    match op {
        "is empty" => !ok || is_empty_value(lhs),
        "is not empty" => ok && !is_empty_value(lhs),
        "equals" => ok && !is_nil(lhs) && !is_nil(rhs) && fmt_v(lhs) == fmt_v(rhs),
        "equals ignoring case" => {
            ok && !is_nil(lhs) && !is_nil(rhs) && equal_fold(&fmt_v(lhs), &fmt_v(rhs))
        }
        "is in" => is_member(lhs, ok, rhs),
        "is greater than" | "is less than" | "is at most" | "is at least" => {
            ok && compare_numeric(op, lhs, rhs)
        }
        _ => false,
    }
}

/// Go `strings.EqualFold`: 글자 수가 같고 글자마다 같거나 단순 대소문자 접기로 같다.
fn equal_fold(a: &str, b: &str) -> bool {
    let (mut x, mut y) = (a.chars(), b.chars());
    loop {
        match (x.next(), y.next()) {
            (None, None) => return true,
            (Some(c), Some(d)) => {
                if c != d
                    && !c.to_lowercase().eq(d.to_lowercase())
                    && !c.to_uppercase().eq(d.to_uppercase())
                {
                    return false;
                }
            }
            _ => return false,
        }
    }
}
