from __future__ import annotations

from tangine import Context, Specs

from .new_opaque_token import new_opaque_token


def generate_reset_token(ctx: Context, specs: Specs) -> None:
    """do: ssac 이름의 NewOpaqueToken."""
    new_opaque_token(ctx, specs)
