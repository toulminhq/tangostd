use std::any::Any;
use std::rc::Rc;

/// `v`의 비교 형: 문자열(JSON 문자열 포함)은 그대로, 정수는 10진, 실수는 지수 없는 10진,
/// JSON 수는 그 표기(정수는 10진, 실수는 `5.0`처럼 소수점이 남는다). 그래서 `5i64`, `"5"`,
/// JSON 5는 모두 `"5"`이고 `"05"`, `"5.0"`, JSON `5e0`은 다르다. 나머지는 `None`.
pub(super) fn scalar_form(v: &dyn Any) -> Option<String> {
    use serde_json::Value as J;
    if let Some(r) = v.downcast_ref::<Rc<dyn Any>>() {
        return scalar_form(r.as_ref());
    }
    if let Some(s) = v.downcast_ref::<String>() {
        return Some(s.clone());
    }
    if let Some(s) = v.downcast_ref::<&'static str>() {
        return Some(s.to_string());
    }
    if let Some(n) = v.downcast_ref::<serde_json::Number>() {
        return Some(n.to_string());
    }
    if let Some(j) = v.downcast_ref::<J>() {
        return match j {
            J::String(s) => Some(s.clone()),
            J::Number(n) => Some(n.to_string()),
            _ => None,
        };
    }
    macro_rules! ints {
        ($($t:ty),*) => {
            $(if let Some(x) = v.downcast_ref::<$t>() { return Some(x.to_string()); })*
        };
    }
    ints!(i64, i32, i16, i8, isize, u64, u32, u16, u8, usize, f64, f32);
    None
}
