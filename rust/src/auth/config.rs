use std::time::Duration;

/// 실행 중 JWT 설정(Go `Config`). 비밀은 환경 변수 이름만 두고, 값은 발급·검증 때마다
/// 환경에서 읽는다(재설정 없이 비밀 교체).
///
/// Go의 `CookieAttrs` 필드는 옮기지 않은 gin 쿠키 도우미만 읽으므로 뺐다.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Config {
    /// 서명 비밀을 담은 환경 변수 이름(예: `"JWT_SECRET"`). 비면 발급·검증이 오류다.
    pub secret_env: String,
    /// `issue_token`이 내는 액세스 토큰 수명.
    pub access_ttl: Duration,
    /// `refresh_token`이 내는 리프레시 토큰 수명.
    pub refresh_ttl: Duration,
    /// 세션 토큰 전달 방식: `"cookie"`, `"bearer"`, `"hybrid"`. 빈 값은 bearer.
    pub mode: String,
}
