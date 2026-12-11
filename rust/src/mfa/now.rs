use std::cell::Cell;
use std::time::SystemTime;

thread_local! {
    /// check_totp가 읽는 시계(Go `now`). 시험이 이 스레드에서만 바꾼다.
    pub(super) static NOW: Cell<fn() -> SystemTime> = Cell::new(SystemTime::now);
}

/// 지금 시각(Go `now()`).
pub(super) fn now() -> SystemTime {
    NOW.with(|n| n.get()())
}
