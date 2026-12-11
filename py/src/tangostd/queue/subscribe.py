from __future__ import annotations

from collections.abc import Callable
from typing import Any

from . import state


def subscribe(topic: str, handler: Callable[[Any, bytes], None]) -> None:
    """topic에 핸들러를 등록한다(Go Subscribe). 한 topic의 핸들러는 등록 순서대로 돈다.
    handler(ctx, msg)의 실패는 예외다. init이나 set_backend 다음에 부른다."""
    with state._mu:
        state._handlers.setdefault(topic, []).append(handler)  # type: ignore[union-attr]
