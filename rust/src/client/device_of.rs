/// 기기 종류를 나눈다(Go `deviceOf`): tablet, mobile, OS를 알면 desktop, 아니면 "".
pub(super) fn device_of(ua: &str, os: &str) -> &'static str {
    let has = |s: &str| ua.contains(s);
    if has("iPad") || has("Tablet") || (has("Android") && !has("Mobile")) {
        "tablet"
    } else if has("iPhone") || has("iPod") || has("Mobile") {
        "mobile"
    } else if !os.is_empty() {
        "desktop"
    } else {
        ""
    }
}
