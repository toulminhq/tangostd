/// User-Agent에서 운영체제 이름을 고른다(Go `osOf`). iPad UA가 "Mac OS X"도 싣기 때문에 iOS를
/// macOS보다 먼저 본다.
pub(super) fn os_of(ua: &str) -> &'static str {
    let has = |s: &str| ua.contains(s);
    if ua.is_empty() {
        ""
    } else if has("Windows") {
        "Windows"
    } else if has("iPhone") || has("iPad") || has("iPod") {
        "iOS"
    } else if has("Android") {
        "Android"
    } else if has("CrOS") {
        "ChromeOS"
    } else if has("Macintosh") || has("Mac OS X") {
        "macOS"
    } else if has("Linux") {
        "Linux"
    } else {
        ""
    }
}
