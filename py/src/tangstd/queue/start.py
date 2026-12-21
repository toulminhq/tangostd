from __future__ import annotations

import threading

from . import state
from .backend import Starter


def start(stop: threading.Event | None = None) -> None:
    """큐 메시지 처리를 시작한다(Go Start). stop이 켜지거나 close가 불릴 때까지 막힌다
    (Go의 ctx 취소 대신 threading.Event; stop을 주면 close가 그것을 켠다). Starter를
    구현한 백엔드면 그 start(stop)에 맡기고 그 예외를 올린다."""
    with state._mu:
        b = state._backend
        ev = stop if stop is not None else threading.Event()
        state._cancel = ev
        state._done = threading.Event()
        d = state._done
    try:
        if isinstance(b, Starter):
            b.start(ev)
            return
        ev.wait()
    finally:
        d.set()
