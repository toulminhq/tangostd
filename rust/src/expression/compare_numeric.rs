use std::any::Any;

use super::numbers::numbers;
use super::numeric_op::numeric_op;

/// `lhs`와 `rhs`를 `%v` 꼴에서 f64로 읽는다(`numbers`). 한쪽이라도 읽히지 않거나 NaN·무한이면
/// false(Go `compareNumeric`).
pub(super) fn compare_numeric(op: &str, lhs: &dyn Any, rhs: &dyn Any) -> bool {
    match numbers(lhs, rhs) {
        Some((fv, tv)) => numeric_op(op, fv, tv),
        None => false,
    }
}
