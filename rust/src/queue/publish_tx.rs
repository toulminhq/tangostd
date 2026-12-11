use std::any::Any;
use std::error::Error;

use super::apply_publish_opts::apply_publish_opts;
use super::init::{ErrNotInitialized, STATE};
use super::publish_option::PublishOption;
use crate::internal::marshal;

/// 호출자의 트랜잭션 안에서 `topic`에 payload를 넣는다(Go `PublishTx`). `tx`는 드라이버
/// 중립이고(Go `any`, nil은 `None`) 지금 백엔드가 기대하는 형으로 바꿔 쓴다. memory
/// 백엔드는 [`ErrTxUnsupported`](super::ErrTxUnsupported)를 돌려준다.
///
/// 커밋하면 행이 폴러에게 보이고, 롤백하면 흔적이 남지 않는다. 커밋·롤백은 호출자 몫이다.
pub fn publish_tx(
    tx: Option<&dyn Any>,
    topic: &str,
    payload: &dyn Any,
    opts: &[PublishOption],
) -> Result<(), Box<dyn Error>> {
    let b = {
        let st = STATE.lock().unwrap_or_else(|e| e.into_inner());
        match (&st.backend, st.inited) {
            (Some(b), true) => b.clone(),
            _ => return Err(Box::new(ErrNotInitialized)),
        }
    };
    let cfg = apply_publish_opts(opts);
    let data = marshal(payload)?;
    b.publish_tx(tx, topic, data.as_bytes(), &cfg)
}
