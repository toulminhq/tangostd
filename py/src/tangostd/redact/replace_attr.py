from __future__ import annotations

from typing import Any, Callable

# REDACTED: 민감한 속성 값 대신 쓰는 값(Go Redacted).
REDACTED = "[REDACTED]"


def replace_attr(sensitive_keys: dict[str, bool]) -> Callable[[list[str], tuple[str, Any]], tuple[str, Any]]:
    """소문자로 바꾼 키가 sensitive_keys에 있는 속성의 값을 가리는 콜백(Go ReplaceAttr).

    Go는 slog.HandlerOptions.ReplaceAttr 콜백(groups, slog.Attr)이다. 파이썬에는
    slog가 없어 속성을 (key, value) 쌍으로 받고 돌려준다. 맵을 바꾸지 않으므로
    동시에 써도 안전하다.
    """
    def fn(groups: list[str], attr: tuple[str, Any]) -> tuple[str, Any]:
        key = attr[0]
        if sensitive_keys.get(key.lower()):
            return (key, REDACTED)
        return attr
    return fn
