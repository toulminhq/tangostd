from __future__ import annotations

import threading
from collections.abc import Callable
from typing import Any

# 패키지 단일 상태(Go의 패키지 변수). 실행 코드가 큐 손잡이를 넘기지 않게
# 패키지 수준 publish·subscribe가 이것을 쓴다.
_mu = threading.RLock()
_handlers: dict[str, list[Callable[[Any, bytes], None]]] | None = None
_backend: Any = None
_cancel: threading.Event | None = None
_done: threading.Event | None = None
_inited = False
