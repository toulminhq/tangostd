from __future__ import annotations


def _truncate_utf8(s: str, max: int) -> str:
    """s를 UTF-8 바이트로 max 이하가 되게 자른다. 문자 중간에서 자르지 않는다(Go truncateUTF8)."""
    b = s.encode("utf-8")
    if len(b) <= max:
        return s
    return b[:max].decode("utf-8", errors="ignore")
