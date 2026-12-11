use std::collections::HashMap;

use super::init::Handler;

/// 토픽의 핸들러를 차례로 부르고 결과 상태를 돌려준다(Go `dispatchMessage`): 핸들러가 없거나
/// 모두 성공하면 `"done"`, 하나라도 실패하면 거기서 멈추고 `"failed"`. 폴링 백엔드가 쓰는
/// 내부 도우미다.
#[cfg_attr(not(test), allow(dead_code))]
pub(super) fn dispatch_message(
    hs: &HashMap<String, Vec<Handler>>,
    topic: &str,
    payload: &[u8],
) -> &'static str {
    let Some(topic_handlers) = hs.get(topic) else {
        return "done";
    };
    for h in topic_handlers {
        if h(payload).is_err() {
            return "failed";
        }
    }
    "done"
}
