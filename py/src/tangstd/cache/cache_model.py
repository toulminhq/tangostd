from __future__ import annotations

from typing import Any, Protocol


class CacheModel(Protocol):
    """캐시(데이터 효율)용 key-value + TTL 저장소(Go CacheModel).

    set은 value를 JSON으로 바꿔 저장한다. get은 저장된 값을 JSON에서 되돌려
    (found, value)로 돌려준다. key가 없거나 만료되면 (False, None)이며 오류가 아니다.
    Go는 dst 포인터에 풀어 넣지만 파이썬은 풀어 낸 값을 돌려준다. ttl은 초(float)다.
    """

    def set(self, key: str, value: Any, ttl: float) -> None: ...

    def get(self, key: str) -> tuple[bool, Any]: ...

    def delete(self, key: str) -> None: ...
