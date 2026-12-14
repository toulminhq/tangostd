from __future__ import annotations

import os
from toulmin import RuleFunc
from .ownership_mapping import OwnershipMapping

_state: dict = {"policy": None, "ownerships": None}


def init(policy: RuleFunc | None, ownerships: list[OwnershipMapping] | None) -> None:
    """Register the trusted host rule before serving requests."""
    _state["ownerships"] = ownerships
    _state["policy"] = None
    if policy is None and os.environ.get("DISABLE_AUTHZ") == "1":
        return
    if not callable(policy):
        raise ValueError("authz policy is required")
    _state["policy"] = policy
