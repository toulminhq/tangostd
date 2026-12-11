from __future__ import annotations

import json
import threading
import time
from typing import Any

from .session_model import SessionModel


class _MemorySession:
    """메모리 SessionModel. 다시 시작하면 데이터가 사라진다."""

    def __init__(self) -> None:
        self._lock = threading.Lock()
        self._store: dict[str, tuple[str, float]] = {}

    def set(self, key: str, value: Any, ttl: float) -> None:
        data = json.dumps(value, separators=(",", ":"), ensure_ascii=False)
        with self._lock:
            self._store[key] = (data, time.monotonic() + ttl)

    def get(self, key: str) -> tuple[bool, Any]:
        """key의 살아 있는 값을 JSON에서 풀어 돌려준다. 없거나 만료되면 (False, None)."""
        with self._lock:
            entry = self._store.get(key)
        if entry is None or time.monotonic() > entry[1]:
            return False, None
        return True, json.loads(entry[0])

    def delete(self, key: str) -> None:
        with self._lock:
            self._store.pop(key, None)


def new_memory_session() -> SessionModel:
    """메모리 SessionModel을 만든다(Go NewMemorySession)."""
    return _MemorySession()
