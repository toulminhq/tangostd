use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::TraceEntry;

/// 오류를 근거 값으로 싼다(`Rc<dyn Any>` 안의 `Box<dyn Error>`).
pub(super) fn err_ev(e: Box<dyn Error>) -> Option<Rc<dyn Any>> {
    Some(Rc::new(e))
}

/// 거부 근거: 오류를 근거로 낸 첫 counter 항목의 근거, 없으면 "forbidden".
pub(super) fn denial_reason(trace: &[TraceEntry]) -> Rc<dyn Any> {
    for t in trace {
        if t.role != "counter" {
            continue;
        }
        if let Some(ev) = &t.evidence {
            if ev.is::<Box<dyn Error>>() {
                return ev.clone();
            }
        }
    }
    Rc::new(Box::<dyn Error>::from("forbidden"))
}
