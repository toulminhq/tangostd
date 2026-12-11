from __future__ import annotations

from typing import Any

from . import state
from .errors import TxUnsupportedError
from .publish_config import PublishConfig


class _MemoryBackend:
    """핸들러를 동기로 부른다 — 영속, 지연, 우선순위 정렬이 없다. 시험과 설정 없는
    개발용이다. 운영에서는 set_backend로 영속 Backend로 바꾼다."""

    def publish(self, ctx: Any, topic: str, data: bytes, cfg: PublishConfig) -> None:
        """topic의 핸들러를 차례로 부르고 첫 예외를 그대로 올린다. 지연·우선순위는 무시한다."""
        with state._mu:
            hs = list((state._handlers or {}).get(topic, []))
        for h in hs:
            h(ctx, data)

    def publish_tx(self, ctx: Any, tx: Any, topic: str, data: bytes, cfg: PublishConfig) -> None:
        """늘 TxUnsupportedError: 동기 배달은 트랜잭션 의미를 지킬 수 없다."""
        raise TxUnsupportedError()


def _new_memory_backend() -> _MemoryBackend:
    return _MemoryBackend()
