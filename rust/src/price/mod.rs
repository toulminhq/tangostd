//! 할인 rule과 가격 계산(Go `price` 패키지). `Pricer::evaluate`가 구매 요청과 가격 사실을 정해진
//! ctx 키(`basePrice`, `coupons`, `promotions`, `membership`, `requestMetadata` …)에 넣고 할인
//! 그래프를 평가한 뒤, 증거가 `DiscountSpec`인 결과의 할인액을 더한다.
//!
//! 규칙 오류(입력 없음·형 틀림·nil)는 Go처럼 verdict -1이고 증거는 `Box<dyn Error>`다
//! (`evidence.downcast_ref::<Box<dyn Error>>()`). `discount` 입력과 할인 증거는 `DiscountSpec`
//! 값, `coupons`·`promotions` 입력은 `Vec<Coupon>`·`Vec<Promotion>`이다.

// 규약대로 rule 서명을 풀어 쓰므로(`Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`) 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use toulmin::{Func, FuncEntry, Registry};

mod build_price_context;
mod bulk_order_spec;
mod bulk_order_spec_name;
mod calc_discount;
mod coupon;
mod discount_arg;
mod discount_spec;
mod discount_spec_name;
mod member_spec;
mod member_spec_name;
mod new_pricer;
mod num_arg;
mod price_context;
mod price_result;
mod pricer;
mod pricer_evaluate;
mod promotion;
mod purchase_request;
mod rule_has_active_promotion;
mod rule_has_coupon;
mod rule_is_already_discounted;
mod rule_is_bulk_order;
mod rule_is_member_level;

pub use bulk_order_spec::BulkOrderSpec;
pub use coupon::Coupon;
pub use discount_spec::DiscountSpec;
pub use member_spec::MemberSpec;
pub use new_pricer::new_pricer;
pub use price_context::PriceContext;
pub use price_result::PriceResult;
pub use pricer::Pricer;
pub use promotion::Promotion;
pub use purchase_request::PurchaseRequest;
pub use rule_has_active_promotion::has_active_promotion;
pub use rule_has_coupon::has_coupon;
pub use rule_is_already_discounted::is_already_discounted;
pub use rule_is_bulk_order::is_bulk_order;
pub use rule_is_member_level::is_member_level;

#[cfg(test)]
mod tests;

/// TANGO 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). discount는 `DiscountSpec`,
/// level·discount는 `MemberSpec`, min-quantity는 `BulkOrderSpec`이 붙었으면 그것에서도 받는다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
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
