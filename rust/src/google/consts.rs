//! tokeninfo 기본 주소, 요청 전에 받는 ID 토큰 길이 상한, 읽는 응답 본문 상한, 한 번의
//! tokeninfo 호출 시간 상한(Go `consts.go`).

use std::time::Duration;

pub(super) const DEFAULT_BASE_URL: &str = "https://oauth2.googleapis.com";
pub(super) const MAX_TOKEN_LEN: usize = 4096;
pub(super) const MAX_BODY_LEN: u64 = 1 << 20;
pub(super) const REQUEST_TIMEOUT: Duration = Duration::from_secs(5);
