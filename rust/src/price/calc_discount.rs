use super::DiscountSpec;

/// `DiscountSpec` 하나의 할인액(Go `calcDiscount`): base_price·rate + fixed를 min·max(0이면
/// 안 씀)로 자른다.
pub(super) fn calc_discount(base_price: f64, db: &DiscountSpec) -> f64 {
    let mut d = base_price * db.rate + db.fixed;
    if db.min > 0.0 && d < db.min {
        d = db.min;
    }
    if db.max > 0.0 && d > db.max {
        d = db.max;
    }
    d
}
