from __future__ import annotations

from collections.abc import Callable
from typing import Any


def _dispatch_message(ctx: Any, hs: dict[str, list[Callable[[Any, bytes], None]]], topic: str, payload: bytes) -> str:
    """topic의 핸들러를 차례로 부르고 하나라도 실패하면 "failed", 아니면(핸들러가 없어도) "done"."""
    for h in hs.get(topic, []):
        try:
            h(ctx, payload)
        except Exception:
            return "failed"
    return "done"
