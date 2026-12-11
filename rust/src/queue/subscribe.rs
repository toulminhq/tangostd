use std::error::Error;
use std::sync::Arc;

use super::init::STATE;

/// `topic`에 핸들러를 등록한다(Go `Subscribe`). 한 토픽의 핸들러는 등록 순서대로 불린다.
/// `init`이나 `set_backend` 뒤에 부른다. 그 전이면 패닉이다(Go는 nil 맵 쓰기 패닉).
pub fn subscribe(
    topic: &str,
    handler: impl Fn(&[u8]) -> Result<(), Box<dyn Error>> + Send + Sync + 'static,
) {
    let mut st = STATE.lock().unwrap_or_else(|e| e.into_inner());
    let Some(hs) = st.handlers.as_mut() else {
        drop(st);
        panic!("queue: Subscribe called before Init or SetBackend");
    };
    hs.entry(topic.to_string())
        .or_default()
        .push(Arc::new(handler));
}
