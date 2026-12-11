from __future__ import annotations

from dataclasses import dataclass, field


@dataclass
class HeaderSpec:
    """검사할 헤더 이름(Go HeaderSpec)."""
    header: str = ""

    def spec_name(self) -> str:
        return "HeaderSpec"

    def validate(self) -> None:
        if self.header == "":
            raise ValueError("HeaderSpec: header is required")


@dataclass
class IPListSpec:
    """IP 목록 기준(Go IPListSpec). purpose는 목록의 역할(예: "blocklist")."""
    purpose: str = ""
    list: list[str] = field(default_factory=list)

    def spec_name(self) -> str:
        return "IPListSpec"

    def validate(self) -> None:
        if self.purpose == "":
            raise ValueError("IPListSpec: Purpose is required")


@dataclass
class OwnerSpec:
    """소유 검사용 데이터 전용 Spec(Go OwnerSpec). 필드가 없다."""

    def spec_name(self) -> str:
        return "OwnerSpec"

    def validate(self) -> None:
        return None


@dataclass
class RoleSpec:
    """역할 검사 기준(Go RoleSpec)."""
    role: str = ""

    def spec_name(self) -> str:
        return "RoleSpec"

    def validate(self) -> None:
        if self.role == "":
            raise ValueError("RoleSpec: Role is required")
