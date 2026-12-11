use std::any::Any;

use crate::internal::fmt_v;

/// `lhs`와 `rhs`를 `%v` 꼴에서 f64로 읽는다(Go `numbers`). 한쪽이 읽히지 않거나 NaN·±Inf면
/// `None`: 파서는 "NaN"과 "Inf"를 받고 NaN과의 순서 비교는 모두 false라, 뒤집은 순서
/// ("is not greater than")가 NaN에 통과해 버리기 때문이다.
pub(super) fn numbers(lhs: &dyn Any, rhs: &dyn Any) -> Option<(f64, f64)> {
    let fv: f64 = fmt_v(lhs).parse().ok()?;
    let tv: f64 = fmt_v(rhs).parse().ok()?;
    if !fv.is_finite() || !tv.is_finite() {
        return None;
    }
    Some((fv, tv))
}
