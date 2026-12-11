use std::sync::Arc;

use super::backend::Backend;
use super::memory_backend::MemoryBackend;

/// memory 백엔드(Go `newMemoryBackend`).
pub(super) fn new_memory_backend() -> Arc<dyn Backend> {
    Arc::new(MemoryBackend)
}
