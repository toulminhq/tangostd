from __future__ import annotations


def _browser_of(ua: str) -> str:
    """ua의 브라우저 이름(Go browserOf). 순서가 중요하다: Edge·Opera·Samsung
    Internet UA에도 "Chrome/"이 있고, Chrome UA에는 "Safari/"가 있다."""
    def has(s: str) -> bool:
        return s in ua
    if ua == "":
        return ""
    if has("Edg/") or has("EdgA/") or has("EdgiOS/"):
        return "Edge"
    if has("OPR/") or has("Opera"):
        return "Opera"
    if has("SamsungBrowser/"):
        return "Samsung Internet"
    if has("Firefox/") or has("FxiOS/"):
        return "Firefox"
    if has("CriOS/") or has("Chrome/") or has("Chromium/"):
        return "Chrome"
    if has("Safari/") and (has("Version/") or has("Mobile/")):
        return "Safari"
    if ua.startswith("curl/"):
        return "curl"
    if ua.startswith("hurl/"):
        return "Hurl"
    return ""
