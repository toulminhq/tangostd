use std::any::Any;

/// a와 b가 같은 비교 가능한 형이고 같은가(Go `sameAttr`). 둘 다 nil이면 같다. Rust에는 Go의
/// 동적 비교가 없으므로 기본형(bool, 문자열, 정수, 실수, char)만 비교하고 나머지(목록·map·구조체)는
/// 늘 다르다.
pub(super) fn same_attr(a: &dyn Any, b: &dyn Any) -> bool {
    if a.is::<()>() || b.is::<()>() {
        return a.is::<()>() && b.is::<()>();
    }
    macro_rules! eq_as {
        ($($t:ty),*) => {
            $(if let (Some(x), Some(y)) = (a.downcast_ref::<$t>(), b.downcast_ref::<$t>()) {
                return x == y;
            })*
        };
    }
    eq_as!(
        bool,
        String,
        &'static str,
        char,
        i8,
        i16,
        i32,
        i64,
        isize,
        u8,
        u16,
        u32,
        u64,
        usize,
        f32,
        f64
    );
    false
}
