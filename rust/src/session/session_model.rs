use std::error::Error;
use std::time::Duration;

/// 사용자에 귀속된 상태용 key-value + TTL 저장소(Go `SessionModel`).
///
/// `set`은 JSON 값을 받아 저장하고, `get`은 저장한 JSON 값을 그대로 돌려준다. 키가 없거나
/// 만료되면 `get`은 오류 없이 `None`이다. Go는 `Get(ctx, key, dst any)`로 `dst`에 풀어 주지만,
/// Rust는 풀린 JSON 값을 돌려주고 형 맞추기는 부르는 쪽이 한다.
pub trait SessionModel: Send + Sync {
    /// key에 value를 ttl 동안 저장한다.
    fn set(
        &self,
        key: &str,
        value: &serde_json::Value,
        ttl: Duration,
    ) -> Result<(), Box<dyn Error>>;
    /// key의 살아 있는 값. 없거나 만료면 `Ok(None)`.
    fn get(&self, key: &str) -> Result<Option<serde_json::Value>, Box<dyn Error>>;
    /// key를 지운다. 없어도 오류가 아니다.
    fn delete(&self, key: &str) -> Result<(), Box<dyn Error>>;
}
