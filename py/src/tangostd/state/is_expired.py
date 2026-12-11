from __future__ import annotations

from datetime import datetime, timezone
from typing import Any

from toulmin import Context, Specs, arg

from .expiry_spec import ExpirySpec


def is_expired(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """지금이 expires-at 뒤면 +1, 아니면 -1(Go IsExpired). expires-at은 형 있는 Spec ExpirySpec으로도
    받으며(형으로 찾음) 입력 expires-at보다 앞선다. ExpirySpec이 없으면 expires-at은 필수이고,
    없거나 datetime이 아니면 -1과 그 예외를 근거로 돌려준다. 시간대 없는 datetime은 UTC로 본다."""
    es = next((s for s in specs or [] if isinstance(s, ExpirySpec)), None)
    if es is not None:
        expires_at = es.expires_at
    else:
        try:
            expires_at = arg(ctx, specs or [], "expires-at", datetime)
        except (ValueError, TypeError) as e:
            return -1.0, e
    if expires_at.tzinfo is None:
        expires_at = expires_at.replace(tzinfo=timezone.utc)
    if not datetime.now(timezone.utc) > expires_at:
        return -1.0, None
    return 1.0, None
