use std::any::Any;
use std::rc::Rc;

use tangine::{StringListSpec, StringLister};

use super::contains_equal::contains_equal;
use super::contains_string::contains_string;
use super::in_comma_list::in_comma_list;
use super::is_nil::is_nil;
use crate::internal::{fmt_v, AnyList};

/// tangdown의 `eval.isInVals`를 배열로 넓힌 것(Go `isMember`): 값이 없거나 nil인 lhs는 어디에도
/// 속하지 않는다. `StringListSpec`이나 `Vec<String>`인 rhs는 lhs의 `%v` 꼴과 정확히 비교하고,
/// `Vec<Rc<dyn Any>>`(TANGDOWN 배열 리터럴)는 원소 하나가 `equals` 규칙으로 lhs와 같으면 속한다.
/// 그 밖의 rhs는 `%v` 꼴의 쉼표 목록이다(항목은 공백을 다듬는다).
pub(super) fn is_member(lhs: &dyn Any, ok: bool, rhs: &dyn Any) -> bool {
    if !ok || is_nil(lhs) {
        return false;
    }
    if let Some(r) = rhs.downcast_ref::<Rc<dyn Any>>() {
        return is_member(lhs, ok, r.as_ref());
    }
    if let Some(list) = rhs.downcast_ref::<StringListSpec>() {
        return contains_string(&list.string_list(), &fmt_v(lhs));
    }
    if let Some(list) = rhs.downcast_ref::<Vec<String>>() {
        return contains_string(list, &fmt_v(lhs));
    }
    if let Some(list) = rhs.downcast_ref::<AnyList>() {
        return contains_equal(lhs, list);
    }
    in_comma_list(&fmt_v(lhs), &fmt_v(rhs))
}
