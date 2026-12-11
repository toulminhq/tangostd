use super::publish_config::PublishConfig;

/// `publish_tx` 옵션(Go `PublishOption`; `with_delay`, `with_priority` 참고).
pub type PublishOption = Box<dyn Fn(&mut PublishConfig)>;
