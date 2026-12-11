from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Optional


@dataclass
class DiscountSpec:
    """할인 기준(Go DiscountSpec). 할인액 = 기본가*rate + fixed, min·max로 자른다(0이면 무시)."""
    name: str = ""
    rate: float = 0.0
    fixed: float = 0.0
    min: float = 0.0
    max: float = 0.0

    def spec_name(self) -> str:
        return "DiscountSpec"

    def validate(self) -> None:
        if self.rate < 0 or self.rate > 1:
            raise ValueError(f"DiscountSpec: Rate must be between 0 and 1, got {self.rate:f}")
        if self.fixed < 0:
            raise ValueError(f"DiscountSpec: Fixed must be non-negative, got {self.fixed:f}")


@dataclass
class BulkOrderSpec:
    """대량 주문 기준(Go BulkOrderSpec)."""
    min_quantity: int = 0

    def spec_name(self) -> str:
        return "BulkOrderSpec"

    def validate(self) -> None:
        if self.min_quantity <= 0:
            raise ValueError(f"BulkOrderSpec: MinQuantity must be positive, got {self.min_quantity}")


@dataclass
class MemberSpec:
    """멤버십 등급 기준과 그 할인(Go MemberSpec). discount는 None일 수 있다."""
    level: str = ""
    discount: Optional[DiscountSpec] = None

    def spec_name(self) -> str:
        return "MemberSpec"

    def validate(self) -> None:
        if self.level == "":
            raise ValueError("MemberSpec: Level must not be empty")


@dataclass
class Coupon:
    """쿠폰(Go Coupon)."""
    code: str = ""
    min_price: float = 0.0


@dataclass
class Promotion:
    """프로모션(Go Promotion)."""
    name: str = ""
    active: bool = False


@dataclass
class PurchaseRequest:
    """구매 요청(Go PurchaseRequest)."""
    product_id: str = ""
    quantity: int = 0
    base_price: float = 0.0
    metadata: Optional[dict[str, Any]] = None


@dataclass
class PriceContext:
    """가격 판정에 쓰는 사실(Go PriceContext)."""
    user: Any = None
    membership: str = ""
    coupons: list[Coupon] = field(default_factory=list)
    promotions: list[Promotion] = field(default_factory=list)
    metadata: Optional[dict[str, Any]] = None


@dataclass
class PriceResult:
    """가격 판정 결과(Go PriceResult)."""
    base_price: float = 0.0
    total_discount: float = 0.0
    final_price: float = 0.0
    applied_discounts: list[DiscountSpec] = field(default_factory=list)
    trace: list[Any] = field(default_factory=list)
