use std::time::Instant;

/// 메모리 캐시 항목: JSON 글과 만료 시각.
pub(super) struct MemoryEntry {
    pub(super) value: String,
    pub(super) expires_at: Instant,
}
