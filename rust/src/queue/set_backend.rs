use std::collections::HashMap;
use std::sync::Arc;

use super::backend::Backend;
use super::init::STATE;

/// 밖에서 만든 백엔드(예: 생성한 postgres 구현)를 설치한다(Go `SetBackend`). 앞서
/// `subscribe`로 등록한 핸들러는 그대로 남는다.
pub fn set_backend(b: Arc<dyn Backend>) {
    let mut st = STATE.lock().unwrap_or_else(|e| e.into_inner());
    st.backend = Some(b);
    if st.handlers.is_none() {
        st.handlers = Some(HashMap::new());
    }
    st.inited = true;
}
