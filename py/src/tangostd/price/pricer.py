from __future__ import annotations

from typing import Any, Optional

from toulmin import EvalOption, MapContext

from .calc_discount import _calc_discount
from .model import DiscountSpec, PriceContext, PriceResult, PurchaseRequest


def _build_price_context(req: PurchaseRequest, pc: PriceContext) -> MapContext:
    """요청과 가격 사실을 toulmin Context로 옮긴다(Go buildPriceContext)."""
    ctx = MapContext()
    ctx.set("productID", req.product_id)
    ctx.set("quantity", req.quantity)
    ctx.set("basePrice", req.base_price)
    ctx.set("requestMetadata", req.metadata)
    ctx.set("user", pc.user)
    ctx.set("membership", pc.membership)
    ctx.set("coupons", pc.coupons)
    ctx.set("promotions", pc.promotions)
    ctx.set("metadata", pc.metadata)
    return ctx


class Pricer:
    """할인 그래프와 총할인 상한으로 최종 가격을 낸다(Go Pricer)."""

    def __init__(self, graph: Any, total_cap: Optional[DiscountSpec] = None) -> None:
        self.graph = graph
        self.total_cap = total_cap

    def evaluate(self, req: PurchaseRequest, pctx: PriceContext) -> PriceResult:
        """할인 그래프를 평가해 근거가 DiscountSpec인 결과의 할인액을 더하고,
        total_cap.max(>0)와 기본가로 자른 뒤 최종 가격을 낸다(Go Evaluate).
        그래프 평가 오류는 그대로 던진다."""
        ctx = _build_price_context(req, pctx)
        results = self.graph.evaluate(ctx, EvalOption(trace=True))
        applied: list[DiscountSpec] = []
        all_trace: list[Any] = []
        total = 0.0
        for r in results:
            if r.trace:
                all_trace.extend(r.trace)
            db = r.evidence
            if r.verdict <= 0 or not isinstance(db, DiscountSpec):
                continue
            total += _calc_discount(req.base_price, db)
            applied.append(db)
        if self.total_cap is not None and self.total_cap.max > 0 and total > self.total_cap.max:
            total = self.total_cap.max
        if total > req.base_price:
            total = req.base_price
        return PriceResult(
            base_price=req.base_price,
            total_discount=total,
            final_price=req.base_price - total,
            applied_discounts=applied,
            trace=all_trace,
        )


def new_pricer(g: Any, total_cap: Optional[DiscountSpec] = None) -> Pricer:
    """할인 그래프와 총할인 상한(None 가능)으로 Pricer를 만든다(Go NewPricer)."""
    return Pricer(g, total_cap)
