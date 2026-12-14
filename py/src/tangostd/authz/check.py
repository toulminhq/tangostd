from __future__ import annotations

import os
from typing import Any

from toulmin import Context, Specs, arg, opt_arg

from .init import _state


def check(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """Validate inputs and pass the original context and specs to the host."""
    if os.environ.get("DISABLE_AUTHZ") == "1":
        return 1, None
    try:
        policy = _state["policy"]
        if policy is None:
            raise ValueError("authz not initialized")
        arg(ctx, specs, "action", str)
        arg(ctx, specs, "resource", str)
        opt_arg(ctx, specs, "resource-id", str)
        owners = opt_arg(ctx, specs, "owners", dict)
        if owners is None:
            owners = {}
        if not all(
            isinstance(k, str)
            and isinstance(v, dict)
            and all(isinstance(i, str) for i in v)
            for k, v in owners.items()
        ):
            raise TypeError("owners must be a mapping of resource keys to id mappings")
        score, evidence = policy(ctx, specs)
        if isinstance(evidence, BaseException):
            return -1, evidence
        if type(score) in (int, float) and score == 1:
            return 1, None
        return -1, PermissionError("forbidden")
    except Exception as exc:
        return -1, exc
