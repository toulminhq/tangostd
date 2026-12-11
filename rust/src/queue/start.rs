use std::error::Error;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::mpsc::{self, Receiver, RecvTimeoutError};
use std::sync::Arc;
use std::thread;
use std::time::Duration;

use super::init::STATE;

/// 처리를 시작하고 멈출 때까지 막는다(Go `Start`). `stop`에 값이 오거나 `close`가 불리면
/// 멈춘다. `stop`의 보내는 쪽이 모두 사라지면 그 뒤로는 `close`로만 멈춘다(취소되지 않는
/// Go `context.Background`). 백엔드가 [`Starter`](super::Starter)면 그 `start`에 맡기고
/// 결과를 돌려주며, 아니면(memory) 멈출 때까지 기다리고 `Ok`다.
pub fn start(stop: Receiver<()>) -> Result<(), Box<dyn Error + Send + Sync>> {
    let b = STATE
        .lock()
        .unwrap_or_else(|e| e.into_inner())
        .backend
        .clone();

    let (cancel, inner) = mpsc::channel::<()>();
    let (done_tx, done_rx) = mpsc::channel::<()>();
    {
        let mut st = STATE.lock().unwrap_or_else(|e| e.into_inner());
        st.cancel = Some(cancel.clone());
        st.done = Some(done_rx);
    }
    // 호출자의 stop을 내부 취소로 옮긴다(Go context.WithCancel의 부모 전파).
    let finished = Arc::new(AtomicBool::new(false));
    let fin = finished.clone();
    thread::spawn(move || loop {
        match stop.recv_timeout(Duration::from_millis(20)) {
            Ok(()) => {
                let _ = cancel.send(());
                return;
            }
            Err(RecvTimeoutError::Disconnected) => return,
            Err(RecvTimeoutError::Timeout) if fin.load(Ordering::Acquire) => return,
            Err(RecvTimeoutError::Timeout) => {}
        }
    });

    let res = match b.as_ref().and_then(|b| b.as_starter()) {
        Some(s) => s.start(&inner),
        None => {
            let _ = inner.recv();
            Ok(())
        }
    };
    finished.store(true, Ordering::Release);
    drop(done_tx);
    res
}
