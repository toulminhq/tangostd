use std::sync::Arc;

use super::memory_cache::MemoryCache;
use super::CacheModel;

/// 메모리 CacheModel을 만든다(Go `NewMemoryCache`). 재시작하면 데이터가 사라진다.
pub fn new_memory_cache() -> Arc<dyn CacheModel> {
    Arc::new(MemoryCache::default())
}
