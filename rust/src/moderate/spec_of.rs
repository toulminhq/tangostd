use std::any::Any;
use std::rc::Rc;

use toulmin::Spec;

/// specs에서 형이 `T`인 첫 Spec(Go `specOf`). 자리가 아니라 형으로 찾는다.
pub(super) fn spec_of<T: Spec>(specs: &[Rc<dyn Spec>]) -> Option<&T> {
    specs
        .iter()
        .find_map(|s| (s.as_ref() as &dyn Any).downcast_ref::<T>())
}
