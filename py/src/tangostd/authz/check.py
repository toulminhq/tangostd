from __future__ import annotations

import json
import os
from pathlib import Path
import subprocess
import tempfile
from typing import Any

from toulmin import Context, Specs, arg, opt_arg

from .init import _state


def check(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """Evaluate data.authz.allow with OPA. Only boolean true grants access."""
    if os.environ.get("DISABLE_AUTHZ") == "1":
        return 1, None
    try:
        if not _state["policy"]:
            raise ValueError("OPA policy not initialized")
        claims, _ = specs.get(ctx, "claim")
        request = {
            "action": arg(ctx, specs, "action", str),
            "resource": arg(ctx, specs, "resource", str),
            "resource_id": opt_arg(ctx, specs, "resource-id", str),
            "claims": {} if claims is None else claims,
        }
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
        with tempfile.TemporaryDirectory() as folder:
            Path(folder, "policy.rego").write_text(_state["policy"], encoding="utf8")
            Path(folder, "owners.json").write_text(
                json.dumps({"owners": owners}), encoding="utf8"
            )
            result = subprocess.run(
                [
                    "opa",
                    "eval",
                    "--format=json",
                    "--stdin-input",
                    "--data",
                    folder,
                    "data.authz.allow",
                ],
                input=json.dumps(request, allow_nan=False),
                text=True,
                capture_output=True,
                check=True,
                timeout=10,
            )
        rows = json.loads(result.stdout).get("result", [])
        if rows and rows[0]["expressions"][0]["value"] is True:
            return 1, None
        return -1, PermissionError("forbidden")
    except (
        ValueError,
        TypeError,
        KeyError,
        IndexError,
        AttributeError,
        OSError,
        subprocess.SubprocessError,
    ) as exc:
        return -1, exc
