from __future__ import annotations

from collections.abc import Callable
from dataclasses import dataclass


@dataclass
class PublishConfig:
    """publish·publish_tx 한 번에 적용하는 선택. 밖에서 만든 Backend가 Delay·Priority를
    읽어 자기 드라이버 호출(우선순위 정렬, 배달 시각)로 옮길 수 있게 공개한다."""

    delay: int = 0  # 초
    priority: str = ""  # "high", "normal", "low"


# PublishOption: publish_tx 호출 하나를 설정한다(with_delay, with_priority).
PublishOption = Callable[[PublishConfig], None]
