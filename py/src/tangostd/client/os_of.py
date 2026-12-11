from __future__ import annotations


def _os_of(ua: str) -> str:
    """ua의 운영체제 이름(Go osOf). iPad UA에도 "Mac OS X"가 있어 iOS를 macOS보다 먼저 본다."""
    def has(s: str) -> bool:
        return s in ua
    if ua == "":
        return ""
    if has("Windows"):
        return "Windows"
    if has("iPhone") or has("iPad") or has("iPod"):
        return "iOS"
    if has("Android"):
        return "Android"
    if has("CrOS"):
        return "ChromeOS"
    if has("Macintosh") or has("Mac OS X"):
        return "macOS"
    if has("Linux"):
        return "Linux"
    return ""
