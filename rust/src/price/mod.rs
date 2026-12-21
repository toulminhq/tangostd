//! 업무 흐름은 tangbiz/tangdown/bizdemo/Price.tangdown.md에 선언한다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod bulk_order_spec;
mod bulk_order_spec_name;
mod calc_discount;
mod coupon;
mod discount_arg;
mod discount_spec;
mod discount_spec_name;
mod member_spec;
mod member_spec_name;
mod num_arg;
mod promotion;
mod rule_has_active_promotion;
mod rule_has_coupon;
mod rule_is_already_discounted;
mod rule_is_bulk_order;
mod rule_is_member_level;

pub use bulk_order_spec::BulkOrderSpec;
pub use coupon::Coupon;
pub use discount_spec::DiscountSpec;
pub use member_spec::MemberSpec;
pub use promotion::Promotion;
pub use rule_has_active_promotion::has_active_promotion;
pub use rule_has_coupon::has_coupon;
pub use rule_is_already_discounted::is_already_discounted;
pub use rule_is_bulk_order::is_bulk_order;
pub use rule_is_member_level::is_member_level;

mod calculate_discount;
pub use calculate_discount::calculate_discount;
mod cap_discount;
pub use cap_discount::cap_discount;
mod sum_discounts;
pub use sum_discounts::sum_discounts;
#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). discount는 `DiscountSpec`,
/// level·discount는 `MemberSpec`, min-quantity는 `BulkOrderSpec`이 붙었으면 그것에서도 받는다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "SumDiscounts",
            FuncEntry {
                func: Func::Do(sum_discounts),
                usage: r#"
in:
  items: "[]any"
out:
  total: float64
  applied: "[]*DiscountSpec"
"#,
            },
        ),
        (
            "CapDiscount",
            FuncEntry {
                func: Func::Do(cap_discount),
                usage: r#"
in:
  base-price: float64
  total: float64
  cap: float64
out:
  discount: float64
  final: float64
"#,
            },
        ),
        (
            "CalculateDiscount",
            FuncEntry {
                func: Func::Do(calculate_discount),
                usage: r#"
in:
  base-price: float64
  discount: "*DiscountSpec"
out:
  item: map[string]any
"#,
            },
        ),
        (
            "HasCoupon",
            FuncEntry {
                func: Func::Rule(has_coupon),
                usage: "
in:
  base-price: float64
  coupons: \"[]Coupon\"
  discount: \"*DiscountSpec\"
",
            },
        ),
        (
            "IsMemberLevel",
            FuncEntry {
                func: Func::Rule(is_member_level),
                usage: "
in:
  membership: string
  level: string
  discount: \"*DiscountSpec\"
",
            },
        ),
        (
            "HasActivePromotion",
            FuncEntry {
                func: Func::Rule(has_active_promotion),
                usage: "
in:
  promotions: \"[]Promotion\"
  discount: \"*DiscountSpec\"
",
            },
        ),
        (
            "IsAlreadyDiscounted",
            FuncEntry {
                func: Func::Rule(is_already_discounted),
                usage: "
in:
  request-metadata: map[string]any
",
            },
        ),
        (
            "IsBulkOrder",
            FuncEntry {
                func: Func::Rule(is_bulk_order),
                usage: "
in:
  quantity: int64
  min-quantity: int64
",
            },
        ),
    ]))
});
