use std::any::Any;
use std::collections::HashMap;
use std::rc::Rc;

use super::is_nil::is_nil;
use crate::internal::{fmt_v, AnyList, AnyMap};

/// "is empty"에서 값이 비었는지(Go `isEmptyValue`): nil, 길이 0인 목록·맵, 또는 `%v` 꼴이 ""인 값.
pub(super) fn is_empty_value(v: &dyn Any) -> bool {
    if is_nil(v) {
        return true;
    }
    if let Some(r) = v.downcast_ref::<Rc<dyn Any>>() {
        return is_empty_value(r.as_ref());
    }
    if let Some(n) = container_len(v) {
        return n == 0;
    }
    fmt_v(v).is_empty()
}

/// 목록·맵 형이면 길이. Go reflect의 Slice·Map 종류에 대응하는 형만 안다.
fn container_len(v: &dyn Any) -> Option<usize> {
    macro_rules! lens {
        ($($t:ty),*) => {
            $(if let Some(x) = v.downcast_ref::<$t>() { return Some(x.len()); })*
        };
    }
    lens!(
        AnyList,
        AnyMap,
        Vec<String>,
        Vec<i64>,
        Vec<f64>,
        Vec<u8>,
        Vec<bool>,
        HashMap<String, String>,
        HashMap<String, i64>
    );
    None
}
