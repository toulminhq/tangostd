use super::DiscountSpec;

/// 회원 등급 기준(Go `MemberSpec`). Go nil `*DiscountSpec`은 `None`이다.
#[derive(Debug, Clone, Default, PartialEq)]
pub struct MemberSpec {
    /// 맞춰 볼 등급(`"basic"`, `"gold"`, `"vip"`).
    pub level: String,
    /// 맞으면 적용할 할인.
    pub discount: Option<DiscountSpec>,
}
