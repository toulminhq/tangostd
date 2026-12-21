from __future__ import annotations

import threading
from typing import Any, Protocol, runtime_checkable

from .publish_config import PublishConfig


class Backend(Protocol):
    """큐 백엔드가 구현하는 접점(Go Backend). publish do와 publish_tx는 지금 설치된
    Backend에 맡긴다. memory 백엔드는 이 패키지에 있고(시험·설정 없는 개발용), 영속
    백엔드는 밖에서 만들어 set_backend로 설치한다. 실패는 예외로 올린다.

    ctx는 publish do가 받은 tangine Context(publish_tx면 호출자가 준 값)다.
    tx는 드라이버 중립(Any)이고 구체 백엔드가 기대하는 형을 확인한다."""

    def publish(self, ctx: Any, topic: str, data: bytes, cfg: PublishConfig) -> None: ...

    def publish_tx(self, ctx: Any, tx: Any, topic: str, data: bytes, cfg: PublishConfig) -> None: ...


@runtime_checkable
class Starter(Protocol):
    """폴링 루프를 가진 백엔드가 구현한다(Go Starter). stop이 켜질 때까지 돈다.
    memory는 루프가 없어 start가 stop만 기다린다."""

    def start(self, stop: threading.Event) -> None: ...

