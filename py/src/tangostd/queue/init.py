from __future__ import annotations

from . import state
from .errors import UnknownBackendError
from .memory_backend import _new_memory_backend


def init(backend_name: str) -> None:
    """memory 백엔드로 큐를 초기화한다(Go Init). "memory"만 받고, 다른 이름(postgres
    포함)은 UnknownBackendError다; 영속 백엔드는 set_backend로 설치한다."""
    with state._mu:
        if backend_name != "memory":
            raise UnknownBackendError('queue: Init only accepts "memory"; use SetBackend for durable backends')
        state._backend = _new_memory_backend()
        state._handlers = {}
        state._inited = True
