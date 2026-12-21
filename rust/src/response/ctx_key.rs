/// 응답 do들이 [`Value`](super::Value)를 두는 예약 ctx 키(Go `CtxKey`). 호스트는
/// [`from`](super::from)으로 읽고, TANGDOWN 문서는 ctx["response"]에 직접 쓰지 않는다.
pub const CTX_KEY: &str = "response";
