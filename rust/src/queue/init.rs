use std::collections::HashMap;
use std::error::Error;
use std::fmt;
use std::sync::mpsc::{Receiver, Sender};
use std::sync::{Arc, Mutex};

use super::backend::Backend;
use super::new_memory_backend::new_memory_backend;

/// `Init`/`set_backend` 전에 발행했다(Go `ErrNotInitialized`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ErrNotInitialized;

impl fmt::Display for ErrNotInitialized {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str("queue: not initialized, call Init first")
    }
}

impl Error for ErrNotInitialized {}

/// 모르는 백엔드 이름(Go `ErrUnknownBackend`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ErrUnknownBackend;

impl fmt::Display for ErrUnknownBackend {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str("queue: unknown backend")
    }
}

impl Error for ErrUnknownBackend {}

/// 토픽 핸들러. 받은 메시지 바이트를 처리한다.
pub(super) type Handler = Arc<dyn Fn(&[u8]) -> Result<(), Box<dyn Error>> + Send + Sync>;

/// 전역 싱글톤 상태(Go 패키지 변수 `handlers`, `backend`, `cancel`, `done`, `inited`).
pub(super) struct State {
    pub(super) inited: bool,
    pub(super) handlers: Option<HashMap<String, Vec<Handler>>>,
    pub(super) backend: Option<Arc<dyn Backend>>,
    pub(super) cancel: Option<Sender<()>>,
    pub(super) done: Option<Receiver<()>>,
}

pub(super) static STATE: Mutex<State> = Mutex::new(State {
    inited: false,
    handlers: None,
    backend: None,
    cancel: None,
    done: None,
});

/// memory 백엔드로 초기화한다(Go `Init`). durable 백엔드는 밖에서 만들어 `set_backend`로
/// 설치한다. `"memory"`만 받고 다른 이름(`"postgres"` 포함)은 오류이며 상태를 바꾸지 않는다.
pub fn init(backend_name: &str) -> Result<(), Box<dyn Error>> {
    let mut st = STATE.lock().unwrap_or_else(|e| e.into_inner());
    match backend_name {
        "memory" => st.backend = Some(new_memory_backend()),
        _ => {
            return Err(
                "queue: Init only accepts \"memory\"; use SetBackend for durable backends".into(),
            )
        }
    }
    st.handlers = Some(HashMap::new());
    st.inited = true;
    Ok(())
}
