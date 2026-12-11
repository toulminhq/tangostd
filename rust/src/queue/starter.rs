use std::error::Error;
use std::sync::mpsc::Receiver;

/// 자체 처리 루프가 있는 백엔드(Go `Starter`, 예: 생성한 postgres 백엔드). `stop`에 값이
/// 오면 루프를 끝내고 돌아온다. 백엔드는 [`Backend::as_starter`](super::Backend::as_starter)로
/// 자신을 내놓는다.
pub trait Starter {
    /// 처리 루프를 돌린다.
    fn start(&self, stop: &Receiver<()>) -> Result<(), Box<dyn Error + Send + Sync>>;
}
