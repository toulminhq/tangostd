use std::net::IpAddr;

use ureq::http::Uri;

/// u에 ID 토큰 보증을 물어도 되는지(Go `allowedTokeninfoURL`): https 주소는 모두, 평문
/// http는 루프백 호스트(localhost, 127.0.0.0/8, ::1)의 로컬 모의 서버만. fetch_tokeninfo는
/// 답을 Google의 것으로 믿으므로 네트워크의 http 주소는 경로의 누구나 답을 위조하게 한다.
pub(super) fn allowed_tokeninfo_url(u: &Uri) -> bool {
    match u.scheme_str() {
        Some("https") => true,
        Some("http") => {
            let host = u.host().unwrap_or("");
            if host == "localhost" {
                return true;
            }
            let host = host.trim_start_matches('[').trim_end_matches(']');
            host.parse::<IpAddr>().is_ok_and(|ip| ip.is_loopback())
        }
        _ => false,
    }
}
