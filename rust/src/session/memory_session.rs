use std::collections::HashMap;
use std::error::Error;
use std::sync::RwLock;
use std::time::{Duration, Instant};

use super::memory_entry::MemoryEntry;
use super::SessionModel;

/// 프로세스 안 map + RwLock, 늦은 만료(Go `memorySession`).
#[derive(Default)]
pub(super) struct MemorySession {
    pub(super) store: RwLock<HashMap<String, MemoryEntry>>,
}

impl SessionModel for MemorySession {
    fn set(
        &self,
        key: &str,
        value: &serde_json::Value,
        ttl: Duration,
    ) -> Result<(), Box<dyn Error>> {
        let data = serde_json::to_string(value)?;
        self.store
            .write()
            .unwrap_or_else(|e| e.into_inner())
            .insert(
                key.to_string(),
                MemoryEntry {
                    value: data,
                    expires_at: Instant::now() + ttl,
                },
            );
        Ok(())
    }

    /// 살아 있는 값을 JSON으로 풀어 돌려준다. 없거나 만료면 `None`.
    fn get(&self, key: &str) -> Result<Option<serde_json::Value>, Box<dyn Error>> {
        let store = self.store.read().unwrap_or_else(|e| e.into_inner());
        match store.get(key) {
            Some(e) if Instant::now() < e.expires_at => Ok(Some(serde_json::from_str(&e.value)?)),
            _ => Ok(None),
        }
    }

    fn delete(&self, key: &str) -> Result<(), Box<dyn Error>> {
        self.store
            .write()
            .unwrap_or_else(|e| e.into_inner())
            .remove(key);
        Ok(())
    }
}
