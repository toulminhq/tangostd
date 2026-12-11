use std::sync::Arc;

use super::memory_session::MemorySession;
use super::SessionModel;

/// 메모리 SessionModel을 만든다(Go `NewMemorySession`). 재시작하면 데이터가 사라진다.
pub fn new_memory_session() -> Arc<dyn SessionModel> {
    Arc::new(MemorySession::default())
}
