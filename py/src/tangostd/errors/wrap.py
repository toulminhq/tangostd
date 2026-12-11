from __future__ import annotations

from .service_error import ServiceError


def wrap(status: int, code: str, message: str, cause: BaseException | None) -> ServiceError:
    """cause를 감싼 ServiceError를 만든다(Go Wrap)."""
    return ServiceError(status=status, code=code, message=message, cause=cause)
