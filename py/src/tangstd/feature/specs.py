from __future__ import annotations

from dataclasses import dataclass
from typing import Any


@dataclass
class AttributeSpec:
    """속성 키·값 기준(Go AttributeSpec)."""
    key: str = ""
    value: Any = None

    def spec_name(self) -> str:
        return "AttributeSpec"

    def validate(self) -> None:
        if self.key == "":
            raise ValueError("AttributeSpec: Key must not be empty")


@dataclass
class PercentageSpec:
    """점진 배포 비율 기준(0.0~1.0, Go PercentageSpec)."""
    percentage: float = 0.0

    def spec_name(self) -> str:
        return "PercentageSpec"

    def validate(self) -> None:
        if self.percentage < 0 or self.percentage > 1:
            raise ValueError(f"PercentageSpec: Percentage must be between 0 and 1, got {self.percentage:f}")


@dataclass
class RegionSpec:
    """지역 기준(Go RegionSpec)."""
    region: str = ""

    def spec_name(self) -> str:
        return "RegionSpec"

    def validate(self) -> None:
        if self.region == "":
            raise ValueError("RegionSpec: Region must not be empty")
