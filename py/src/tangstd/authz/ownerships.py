from __future__ import annotations

from .init import _state
from .ownership_mapping import OwnershipMapping


def ownerships() -> list[OwnershipMapping] | None:
    """init에 넘긴 @ownership 매핑(Go Ownerships)."""
    return _state["ownerships"]
