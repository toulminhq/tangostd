use super::configure::GLOBAL_CFG;
use super::Config;

/// 패키지 설정의 사본(Go `currentConfig`).
pub(super) fn current_config() -> Config {
    GLOBAL_CFG.read().unwrap_or_else(|e| e.into_inner()).clone()
}
