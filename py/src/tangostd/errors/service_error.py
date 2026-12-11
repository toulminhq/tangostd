from __future__ import annotations

from typing import Any


class ServiceError(Exception):
    """서비스 계층이 돌려주는 표준 오류(Go errors.ServiceError).

    host 처리기가 status·message로 응답한다. cause는 서버 쪽 기록용이며
    클라이언트에 돌려주지 않는다. cause는 __cause__에도 걸어 예외 사슬을 잇는다.
    """

    def __init__(self, status: int = 0, code: str = "", message: str = "",
                 details: dict[str, Any] | None = None, cause: BaseException | None = None):
        super().__init__(message)
        self.status = status
        self.code = code
        self.message = message
        self.details = details
        self.cause = cause
        self.__cause__ = cause

    def __str__(self) -> str:
        return self.message

    def unwrap(self) -> BaseException | None:
        """원인 오류(Go Unwrap)."""
        return self.cause
