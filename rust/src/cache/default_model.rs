use std::sync::{Arc, RwLock};

use super::CacheModel;

pub(super) static DEFAULT_MODEL: RwLock<Option<Arc<dyn CacheModel>>> = RwLock::new(None);

/// Set·Get·Delete do가 쓰는 패키지 기본 모델을 정한다(Go `Init`). `None`은 Go `Init(nil)`.
pub fn init(model: Option<Arc<dyn CacheModel>>) {
    *DEFAULT_MODEL.write().unwrap_or_else(|e| e.into_inner()) = model;
}
