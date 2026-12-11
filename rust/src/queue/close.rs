use super::init::STATE;

/// 처리 루프를 멈추고(있으면) `start`가 돌아오길 기다린 뒤 전역 상태를 비운다(Go `Close`).
pub fn close() -> Result<(), Box<dyn std::error::Error>> {
    let (c, d) = {
        let mut st = STATE.lock().unwrap_or_else(|e| e.into_inner());
        (st.cancel.take(), st.done.take())
    };
    if let Some(c) = c {
        let _ = c.send(());
    }
    if let Some(d) = d {
        // start가 끝나면 보내는 쪽이 사라져 recv가 돌아온다.
        let _ = d.recv();
    }
    let mut st = STATE.lock().unwrap_or_else(|e| e.into_inner());
    st.inited = false;
    st.handlers = None;
    st.backend = None;
    st.cancel = None;
    st.done = None;
    Ok(())
}
