use super::publish_option::PublishOption;

/// 전달 지연(초)을 정한다(Go `WithDelay`).
pub fn with_delay(seconds: i64) -> PublishOption {
    Box::new(move |c| c.delay = seconds)
}
