from __future__ import annotations

from . import state
from .backend import Backend


def set_backend(b: Backend) -> None:
    """밖에서 만든 Backend(예: 생성한 postgres 구현)를 설치한다(Go SetBackend).
    set_backend 전에 subscribe로 등록한 핸들러는 바꿔도 남는다."""
    with state._mu:
        state._backend = b
        if state._handlers is None:
            state._handlers = {}
        state._inited = True
