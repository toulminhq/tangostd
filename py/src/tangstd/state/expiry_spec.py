from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime, timezone


@dataclass
class ExpirySpec:
    """만료 검사용 만료 시각(Go ExpirySpec). expires_at은 시간대 있는 datetime."""

    expires_at: datetime = field(default_factory=lambda: datetime.min.replace(tzinfo=timezone.utc))

    def spec_name(self) -> str:
        return "ExpirySpec"

    def validate(self) -> None:
        """검증은 문맥에 따르므로 늘 통과한다."""
