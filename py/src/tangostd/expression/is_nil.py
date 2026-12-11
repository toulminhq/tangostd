from __future__ import annotations

from typing import Any


def _is_nil(v: Any) -> bool:
    """v가 None인지(Go isNil). 파이썬에는 형 있는 nil이 없어 None만 nil이다."""
    return v is None
