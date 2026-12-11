from __future__ import annotations

from enum import Enum


class Kind(str, Enum):
    """워크플로가 무엇으로 답하는지(Go Kind). 마지막에 부른 kind do가 이긴다.
    kind do가 하나도 돌지 않았으면 Value.kind는 빈 문자열이다(Go의 영값 "")."""

    JSON = "json"              # body를 JSON으로 (json, json_status)
    NO_CONTENT = "no-content"  # 본문 없이 204 (no_content)
    REDIRECT = "redirect"      # status와 Location 헤더 (redirect)
    FILE = "file"              # file을 내려받기·인라인으로 (file)
