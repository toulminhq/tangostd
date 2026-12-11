/// 구매에 쓸 수 있는 쿠폰(Go `Coupon`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Coupon {
    pub code: String,
    pub min_price: f64,
}
