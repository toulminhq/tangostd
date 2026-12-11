use std::any::Any;
use std::error::Error;

use super::publish_config::PublishConfig;
use super::starter::Starter;

/// 큐 백엔드(Go `Backend`). `publish` do와 `publish_tx`는 지금 설치된 백엔드에 맡긴다.
///
/// memory 백엔드는 이 패키지에 있다(시험·설정 없는 개발용). postgres 같은 durable 백엔드는
/// 밖에서 만들어 `set_backend`로 설치한다. 이 패키지는 DB 드라이버를 쓰지 않는다.
pub trait Backend: Send + Sync {
    /// 직렬화한 payload를 `topic`에 넣는다. memory는 핸들러를 동기 호출하고, durable 백엔드는
    /// 행을 저장하고 돌아온다.
    fn publish(&self, topic: &str, data: &[u8], cfg: &PublishConfig) -> Result<(), Box<dyn Error>>;

    /// 호출자의 트랜잭션 안에서 넣는다. `tx`는 드라이버마다 다르고(Go `any`, nil은 `None`),
    /// 구현체가 기대하는 형으로 바꿔 쓴다. 트랜잭션 발행을 못 하는 백엔드(memory)는
    /// [`ErrTxUnsupported`](super::ErrTxUnsupported)를 돌려준다.
    fn publish_tx(
        &self,
        tx: Option<&dyn Any>,
        topic: &str,
        data: &[u8],
        cfg: &PublishConfig,
    ) -> Result<(), Box<dyn Error>>;

    /// 자체 처리 루프가 있으면 그 [`Starter`](Go의 `b.(Starter)` 형 단언). 기본은 없음.
    fn as_starter(&self) -> Option<&dyn Starter> {
        None
    }
}
