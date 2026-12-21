//! 메시지 발행·구독 런타임(Go `queue` 패키지). 발행 `Publish`는 tangine do이고 나머지
//! (초기화·구독·처리 시작·트랜잭션 발행)는 Rust API다. memory 백엔드는 `Publish` 때 같은
//! 프로세스의 핸들러를 동기 호출하고, durable 백엔드는 밖에서 만들어 `set_backend`로 설치한다.
//! 상태는 전역 싱글톤이고 `close`가 비운다.
//!
//! Go와 다른 점: 핸들러와 백엔드 메서드는 Go `context.Context`를 받지 않고, `start`는 ctx 대신
//! 호출자의 `Receiver<()>`로 멈춘다. `WithTx`(ctx에 트랜잭션 싣기)와 OpenTelemetry
//! `traceparent` 도우미는 옮기지 않았다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod apply_publish_opts;
mod backend;
mod close;
mod dispatch_message;
mod init;
mod memory_backend;
mod new_memory_backend;
mod publish;
mod publish_config;
mod publish_option;
mod publish_tx;
mod set_backend;
mod start;
mod starter;
mod subscribe;
mod with_delay;
mod with_priority;

pub use backend::Backend;
pub use close::close;
pub use init::{init, ErrNotInitialized, ErrUnknownBackend};
pub use memory_backend::ErrTxUnsupported;
pub use publish::publish;
pub use publish_config::PublishConfig;
pub use publish_option::PublishOption;
pub use publish_tx::publish_tx;
pub use set_backend::set_backend;
pub use start::start;
pub use starter::Starter;
pub use subscribe::subscribe;
pub use with_delay::with_delay;
pub use with_priority::with_priority;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([(
        "Publish",
        FuncEntry {
            func: Func::Do(publish),
            usage: "
in:
  topic: string
  payload: any
  delay: int64
  priority: string
",
        },
    )]))
});
