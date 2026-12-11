use std::any::Any;
use std::collections::HashMap;
use std::rc::Rc;

/// 민감한 속성 값 자리에 쓰는 가린 값(Go `Redacted`).
pub const REDACTED: &str = "[REDACTED]";

/// 소문자로 바꾼 키가 `sensitive_keys`에 true로 있는 속성의 값을 `REDACTED`로 가리는 콜백을
/// 돌려준다(Go `ReplaceAttr`). Go는 `slog.HandlerOptions.ReplaceAttr` 콜백(그룹 목록, `slog.Attr`)이고,
/// Rust에는 slog가 없어 속성을 (키, 값) 쌍으로 받는다. 콜백은 맵을 읽기만 하므로 여러 곳에서
/// 같이 써도 된다.
pub fn replace_attr(
    sensitive_keys: HashMap<String, bool>,
) -> impl Fn(&[String], (String, Rc<dyn Any>)) -> (String, Rc<dyn Any>) {
    move |_groups, (key, value)| {
        if sensitive_keys
            .get(&key.to_lowercase())
            .copied()
            .unwrap_or(false)
        {
            (key, Rc::new(REDACTED.to_string()))
        } else {
            (key, value)
        }
    }
}
