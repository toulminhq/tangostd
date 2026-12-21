use std::any::Any;
use std::rc::Rc;

use tangine::{specs_get, Context, Spec};

use super::decide::decide;

/// 왼쪽 "value"를 `tangine::arg`이 아니라 `specs_get`으로 읽는다(Go `judge`): nil도 이 규칙들이
/// 판정하는 값(비어 있고 아무것과도 같지 않음)이라 `compare`까지 가야 한다. 입력이 없으면
/// (InSpec 없음, 경로 없음, 맨 위 참조가 안 풀림) tangdown의 값 없음(ok=false)이다. `rhs_name`이
/// 있으면 오른쪽은 Go `OptArg[any]`처럼 읽는다: tangdown는 오른쪽이 풀렸는지 보지 않으므로 없으면
/// nil이다.
pub(super) fn judge(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    op: &str,
    rhs_name: &str,
    negate: bool,
) -> (f64, Option<Rc<dyn Any>>) {
    let lhs = specs_get(ctx, specs, "value");
    let ok = lhs.is_some();
    let lhs: Rc<dyn Any> = lhs.unwrap_or_else(|| Rc::new(()));
    let rhs: Rc<dyn Any> = if rhs_name.is_empty() {
        Rc::new(())
    } else {
        specs_get(ctx, specs, rhs_name).unwrap_or_else(|| Rc::new(()))
    };
    decide(op, &lhs, ok, &rhs, !rhs_name.is_empty(), negate)
}
