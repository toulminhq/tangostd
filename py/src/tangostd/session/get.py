from __future__ import annotations

from toulmin import Context, Specs, arg

from .require_model import _require_model


def get(ctx: Context, specs: Specs) -> None:
    """Return presence and value, including an empty value on a miss."""
    key = arg(ctx, specs, "key", str)
    found, value = _require_model().get(key)
    if not found:
        value = ""
    if not isinstance(value, str):
        raise TypeError(f"session: stored value for {key!r} is not a string, got {type(value).__name__}")
    specs.set(ctx, "found", found)
    specs.set(ctx, "value", value)
