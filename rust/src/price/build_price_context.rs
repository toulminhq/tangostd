use std::rc::Rc;

use toulmin::{Context, MapContext};

use super::{PriceContext, PurchaseRequest};

/// 구매 요청과 가격 사실을 정해진 키로 ctx에 넣는다(Go `buildPriceContext`). `quantity`는 `i64`,
/// `coupons`는 `Vec<Coupon>`, `promotions`는 `Vec<Promotion>`이다.
pub(super) fn build_price_context(req: &PurchaseRequest, pc: &PriceContext) -> Rc<dyn Context> {
    let ctx = MapContext::new();
    ctx.set("productID", Rc::new(req.product_id.clone()));
    ctx.set("quantity", Rc::new(req.quantity));
    ctx.set("basePrice", Rc::new(req.base_price));
    ctx.set("requestMetadata", Rc::new(req.metadata.clone()));
    ctx.set("user", pc.user.clone());
    ctx.set("membership", Rc::new(pc.membership.clone()));
    ctx.set("coupons", Rc::new(pc.coupons.clone()));
    ctx.set("promotions", Rc::new(pc.promotions.clone()));
    ctx.set("metadata", Rc::new(pc.metadata.clone()));
    Rc::new(ctx)
}
