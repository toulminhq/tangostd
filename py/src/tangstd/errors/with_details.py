from __future__ import annotations

from typing import Any

from .service_error import ServiceError


def with_details(err: ServiceError | None, details: dict[str, Any] | None) -> ServiceError | None:
    """err에 details를 붙여 돌려준다. err가 None이면 None(Go WithDetails)."""
    if err is None:
        return None
    err.details = details
    return err
