use super::consts::DEFAULT_BASE_URL;

/// 환경 변수 env_name에서 tokeninfo 기본 주소를 읽는다(앞뒤 공백과 끝의 `/`를 뗀다)(Go
/// `baseURL`). env_name이 비었거나 변수가 없으면 DEFAULT_BASE_URL이다. 주소만 바뀌고
/// 클레임은 여전히 validate_claims가 검사한다.
pub(super) fn base_url(env_name: &str) -> String {
    if env_name.is_empty() {
        return DEFAULT_BASE_URL.into();
    }
    let v = std::env::var(env_name).unwrap_or_default();
    let base = v.trim().trim_end_matches('/');
    if base.is_empty() {
        return DEFAULT_BASE_URL.into();
    }
    base.into()
}
