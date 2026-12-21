from __future__ import annotations

from .service_error import ServiceError


def new(status: int, code: str, message: str) -> ServiceError:
    """원인 없는 ServiceError를 만든다(Go New)."""
    return ServiceError(status=status, code=code, message=message)
