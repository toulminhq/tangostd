use std::sync::Arc;

use crate::cache::{new_memory_cache, CacheModel};
use serde_json::Value;
use std::{error::Error, time::Duration};

struct MemorySession(Arc<dyn CacheModel>);
impl SessionModel for MemorySession {
    fn set(&self, key: &str, value: &Value, ttl: Duration) -> Result<(), Box<dyn Error>> {
        self.0.set(key, value, ttl)
    }
    fn get(&self, key: &str) -> Result<Option<Value>, Box<dyn Error>> {
        self.0.get(key)
    }
    fn delete(&self, key: &str) -> Result<(), Box<dyn Error>> {
        self.0.delete(key)
    }
}

use super::SessionModel;

/// 메모리 SessionModel을 만든다(Go `NewMemorySession`). 재시작하면 데이터가 사라진다.
pub fn new_memory_session() -> Arc<dyn SessionModel> {
    Arc::new(MemorySession(new_memory_cache()))
}
