from __future__ import annotations

from dataclasses import dataclass


@dataclass
class OwnerSpec:
    """소유 검사용 데이터 전용 Spec(Go OwnerSpec). 기준이 없어 IsOwner는 받기만 하고 읽지 않는다."""

    def spec_name(self) -> str:
        return "OwnerSpec"

    def validate(self) -> None:
        """필수 필드가 없어 늘 통과한다."""
