use std::any::Any;
use std::rc::Rc;

use crate::internal::is_nil;

/// `v`가 nil인지(Go `isNilValue`). Rust에는 형 있는 nil(nil 포인터·map 등)이 없어 nil
/// `()`와, 그것을 한 겹 더 싼 `Rc<dyn Any>`만 nil로 본다.
pub(super) fn is_nil_value(v: &dyn Any) -> bool {
    if let Some(r) = v.downcast_ref::<Rc<dyn Any>>() {
        return is_nil_value(r.as_ref());
    }
    is_nil(v)
}
