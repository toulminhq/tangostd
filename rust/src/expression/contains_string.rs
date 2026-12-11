/// `want`이 `items` 중 하나와 정확히 같은지(Go `containsString`).
pub(super) fn contains_string(items: &[String], want: &str) -> bool {
    items.iter().any(|item| item == want)
}
