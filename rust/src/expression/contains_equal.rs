use std::any::Any;
use std::rc::Rc;

use super::compare::compare;

/// `lhs`가 `items` 중 하나와 `equals`와 같은 규칙으로 같은지(Go `containsEqual`): 두 `%v` 꼴이
/// 같으면 된다(그래서 `2i64`는 `"2"`와 맞고, nil 원소는 아무것과도 맞지 않는다).
pub(super) fn contains_equal(lhs: &dyn Any, items: &[Rc<dyn Any>]) -> bool {
    items
        .iter()
        .any(|item| compare("equals", lhs, true, item.as_ref()))
}
