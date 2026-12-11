use super::publish_config::PublishConfig;
use super::publish_option::PublishOption;

/// 옵션을 차례로 적용한 설정(Go `applyPublishOpts`). 우선순위 기본값은 `"normal"`이다.
pub(super) fn apply_publish_opts(opts: &[PublishOption]) -> PublishConfig {
    let mut cfg = PublishConfig {
        priority: "normal".into(),
        ..Default::default()
    };
    for o in opts {
        o(&mut cfg);
    }
    cfg
}
