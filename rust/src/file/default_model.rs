use std::sync::{Arc, RwLock};

use super::FileModel;

pub(super) static DEFAULT_MODEL: RwLock<Option<Arc<dyn FileModel>>> = RwLock::new(None);

/// Upload·Download·Delete do가 쓰는 패키지 기본 모델을 정한다(Go `Init`). 앱 시작 때 한 번
/// 부른다. `None`은 Go `Init(nil)`.
pub fn init(model: Option<Arc<dyn FileModel>>) {
    *DEFAULT_MODEL.write().unwrap_or_else(|e| e.into_inner()) = model;
}
