from __future__ import annotations


def _device_of(ua: str, os: str) -> str:
    """기기 종류(Go deviceOf): tablet, mobile, OS를 알면 desktop, 아니면 ""."""
    def has(s: str) -> bool:
        return s in ua
    if has("iPad") or has("Tablet") or (has("Android") and not has("Mobile")):
        return "tablet"
    if has("iPhone") or has("iPod") or has("Mobile"):
        return "mobile"
    if os != "":
        return "desktop"
    return ""
