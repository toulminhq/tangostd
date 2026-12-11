/// User-Agent에서 브라우저 이름을 고른다(Go `browserOf`). 다른 브라우저의 이름을 같이 싣는
/// 브라우저(Edge, Opera, Samsung Internet은 "Chrome/"을, Chrome은 "Safari/"를 싣는다)를 먼저 본다.
pub(super) fn browser_of(ua: &str) -> &'static str {
    let has = |s: &str| ua.contains(s);
    if ua.is_empty() {
        ""
    } else if has("Edg/") || has("EdgA/") || has("EdgiOS/") {
        "Edge"
    } else if has("OPR/") || has("Opera") {
        "Opera"
    } else if has("SamsungBrowser/") {
        "Samsung Internet"
    } else if has("Firefox/") || has("FxiOS/") {
        "Firefox"
    } else if has("CriOS/") || has("Chrome/") || has("Chromium/") {
        "Chrome"
    } else if has("Safari/") && (has("Version/") || has("Mobile/")) {
        "Safari"
    } else if ua.starts_with("curl/") {
        "curl"
    } else if ua.starts_with("hurl/") {
        "Hurl"
    } else {
        ""
    }
}
