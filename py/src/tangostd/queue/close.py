from __future__ import annotations

from . import state


def close() -> None:
    """폴링 루프를 멈추고(있으면) start가 돌아오기를 기다린 뒤 패키지 상태를 비운다(Go Close)."""
    with state._mu:
        c, d = state._cancel, state._done
    if c is not None:
        c.set()
    if d is not None:
        d.wait()
    with state._mu:
        state._inited = False
        state._handlers = None
        state._backend = None
        state._cancel = None
        state._done = None
