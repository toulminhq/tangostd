from __future__ import annotations

import re


def _has_dot_dot(p: str) -> bool:
    """p를 "/"와 "\\"로 나눈 요소 중 ".."가 있는지. 요청 자료로 만든 File 경로가
    "../"로 폴더를 벗어나지 못하게 한다."""
    return any(el == ".." for el in re.split(r"[/\\]", p))
