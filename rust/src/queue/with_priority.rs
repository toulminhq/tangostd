use super::publish_option::PublishOption;

/// 우선순위("high", "normal", "low")를 정한다(Go `WithPriority`).
pub fn with_priority(p: &str) -> PublishOption {
    let p = p.to_string();
    Box::new(move |c| c.priority = p.clone())
}
