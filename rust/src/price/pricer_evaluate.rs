use toulmin::{EvalOption, TraceEntry};

use super::build_price_context::build_price_context;
use super::calc_discount::calc_discount;
use super::{DiscountSpec, PriceContext, PriceResult, Pricer, PurchaseRequest};

impl Pricer {
    /// 할인 그래프를 평가하고 최종 가격을 계산한다(Go `Pricer.Evaluate`). 판정이 양수이고 증거가 `DiscountSpec`인
    /// 결과마다 할인액을 더하고, total_cap의 max(양수일 때)와 기준가로 합계를 자른다.
    pub fn evaluate(
        &self,
        req: &PurchaseRequest,
        pctx: &PriceContext,
    ) -> Result<PriceResult, toulmin::Error> {
        let ctx = build_price_context(req, pctx);
        let opt = EvalOption {
            trace: true,
            ..Default::default()
        };
        let results = self.graph.evaluate(&ctx, Some(&opt))?;
        let mut applied: Vec<DiscountSpec> = Vec::new();
        let mut all_trace: Vec<TraceEntry> = Vec::new();
        let mut total_discount = 0.0;
        for r in &results {
            all_trace.extend(r.trace.iter().cloned());
            if r.verdict <= 0.0 {
                continue;
            }
            let Some(db) = r
                .evidence
                .as_ref()
                .and_then(|e| e.downcast_ref::<DiscountSpec>())
            else {
                continue;
            };
            total_discount += calc_discount(req.base_price, db);
            applied.push(db.clone());
        }
        if let Some(cap) = &self.total_cap {
            if cap.max > 0.0 && total_discount > cap.max {
                total_discount = cap.max;
            }
        }
        if total_discount > req.base_price {
            total_discount = req.base_price;
        }
        Ok(PriceResult {
            base_price: req.base_price,
            total_discount,
            final_price: req.base_price - total_discount,
            applied_discounts: applied,
            trace: all_trace,
        })
    }
}
