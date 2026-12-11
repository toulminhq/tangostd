use std::any::Any;
use std::rc::Rc;

/// 값이 nil(`()`)인지(Go `isNil`). `Rc<dyn Any>`로 한 번 더 싼 값은 풀어서 본다. Rust에는 Go의
/// 형 있는 nil(nil 포인터·맵·슬라이스)이 없어 `()`만 nil이다.
pub(super) fn is_nil(v: &dyn Any) -> bool {
    if let Some(r) = v.downcast_ref::<Rc<dyn Any>>() {
        return is_nil(r.as_ref());
    }
    v.is::<()>()
}
