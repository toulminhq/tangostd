use std::error::Error;
use std::sync::Arc;

use super::default_model::DEFAULT_MODEL;
use super::CacheModel;

/// [`init`](super::init)이 정한 모델. 그 전이면 panic 대신 오류다(Go `requireModel`).
pub(super) fn require_model() -> Result<Arc<dyn CacheModel>, Box<dyn Error>> {
    DEFAULT_MODEL
        .read()
        .unwrap_or_else(|e| e.into_inner())
        .clone()
        .ok_or_else(|| "cache: model not configured (call cache.Init first)".into())
}
