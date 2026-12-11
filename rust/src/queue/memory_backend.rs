use std::any::Any;
use std::error::Error;
use std::fmt;

use super::backend::Backend;
use super::init::STATE;
use super::publish_config::PublishConfig;

/// 지금 백엔드가 트랜잭션 발행을 못 한다(Go `ErrTxUnsupported`; memory 백엔드).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ErrTxUnsupported;

impl fmt::Display for ErrTxUnsupported {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str("queue: tx-bound publish not supported by current backend")
    }
}

impl Error for ErrTxUnsupported {}

/// 핸들러를 동기 호출하는 백엔드(Go `memoryBackend`). 영속성·지연·우선순위가 없다.
/// 시험과 설정 없는 개발용이다.
pub(super) struct MemoryBackend;

impl Backend for MemoryBackend {
    /// 토픽의 핸들러를 차례로 부르고 첫 오류를 돌려준다(Go `memoryBackend.Publish`). 지연과
    /// 우선순위는 무시한다. 핸들러를 부르는 동안 전역 잠금을 쥐지 않는다.
    fn publish(&self, topic: &str, data: &[u8], _: &PublishConfig) -> Result<(), Box<dyn Error>> {
        let hs = {
            let st = STATE.lock().unwrap_or_else(|e| e.into_inner());
            st.handlers
                .as_ref()
                .and_then(|m| m.get(topic))
                .cloned()
                .unwrap_or_default()
        };
        for h in hs {
            h(data)?;
        }
        Ok(())
    }

    /// 늘 [`ErrTxUnsupported`](Go `memoryBackend.PublishTx`): 동기 호출로는 트랜잭션 의미를
    /// 지킬 수 없다.
    fn publish_tx(
        &self,
        _: Option<&dyn Any>,
        _: &str,
        _: &[u8],
        _: &PublishConfig,
    ) -> Result<(), Box<dyn Error>> {
        Err(Box::new(ErrTxUnsupported))
    }
}
