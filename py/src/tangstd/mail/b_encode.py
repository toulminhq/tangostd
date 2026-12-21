from __future__ import annotations

import base64

# Go mime.BEncoding: 인코딩된 낱말 하나는 75자 이하("=?utf-8?b?" + 본문 + "?=").
_MAX_CONTENT_LEN = 75 - len("=?utf-8?b?") - len("?=")


def _needs_encoding(s: str) -> bool:
    return any((c < " " or c > "~") and c != "\t" for c in s)


def _b_encode(s: str) -> str:
    """Go mime.BEncoding.Encode("utf-8", s): 인쇄 가능한 ASCII(와 탭)만 있으면 그대로,
    아니면 RFC 2047 B 인코딩 낱말들(글자를 쪼개지 않고, 공백으로 이음). 그래서 제목의
    CR/LF가 헤더를 더하지 못한다."""
    if not _needs_encoding(s):
        return s
    words: list[str] = []
    cur = b""
    for ch in s:
        b = ch.encode("utf-8", "surrogateescape")
        n = len(cur) + len(b)
        if cur and (n + 2) // 3 * 4 > _MAX_CONTENT_LEN:
            words.append(cur)
            cur = b""
        cur += b
    words.append(cur)
    return " ".join("=?utf-8?b?" + base64.b64encode(w).decode() + "?=" for w in words)
