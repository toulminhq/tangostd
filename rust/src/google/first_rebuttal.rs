use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::TraceEntry;

/// 반박 규칙의 판정: +1과 오류 근거(`Box<dyn Error>`). first_rebuttal이 이 근거를 읽는다.
pub(super) fn rebuttal(msg: &str) -> (f64, Option<Rc<dyn Any>>) {
    let err: Box<dyn Error> = msg.into();
    (1.0, Some(Rc::new(err)))
}

/// trace(선언 순서)에서 활성화된 첫 counter의 오류 근거를 돌려주고, 오류를 가진 것이
/// 없으면 일반 거절 오류를 돌려준다(Go `firstRebuttal`).
pub(super) fn first_rebuttal(trace: &[TraceEntry]) -> Box<dyn Error> {
    for e in trace {
        if e.role != "counter" || !e.activated {
            continue;
        }
        if let Some(err) = e
            .evidence
            .as_ref()
            .and_then(|v| v.downcast_ref::<Box<dyn Error>>())
        {
            return err.to_string().into();
        }
    }
    "google: claims rejected".into()
}
