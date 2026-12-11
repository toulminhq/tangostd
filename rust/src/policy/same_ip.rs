use std::net::IpAddr;

/// `a`와 `b`가 같은 주소인지(Go `sameIP`). 둘 다 IP로 읽어 IPv4 사상 주소를 풀고 견주므로
/// `"::ffff:10.0.0.1"`은 `"10.0.0.1"`, `"2001:DB8::1"`은 `"2001:db8::1"`과 같다. IP가 아닌
/// 문자열은 같을 때만 같고, 빈 문자열은 무엇과도 같지 않다.
pub(super) fn same_ip(a: &str, b: &str) -> bool {
    if a.is_empty() || b.is_empty() {
        return false;
    }
    match (a.parse::<IpAddr>(), b.parse::<IpAddr>()) {
        (Ok(pa), Ok(pb)) => pa.to_canonical() == pb.to_canonical(),
        _ => a == b,
    }
}
