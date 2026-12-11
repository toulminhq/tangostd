use crate::internal::AnyMap;

/// `m[key]`가 문자열이면 그 값, 아니면 ""(Go `claim`).
pub(super) fn claim(m: &AnyMap, key: &str) -> String {
    m.get(key)
        .and_then(|v| v.downcast_ref::<String>())
        .cloned()
        .unwrap_or_default()
}
