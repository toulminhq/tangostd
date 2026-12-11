use std::env;

use super::smtp_config::SmtpConfig;

/// SMTP_HOST, SMTP_PORT(없거나 잘못됐거나 양수가 아니면 587), MAIL_FROM(없으면 default_from),
/// APP_BASE_URL(끝의 `/`를 떼고, 없으면 default_base)을 읽는다(Go `loadSMTPConfig`). 둘째 값은
/// SMTP_HOST가 비지 않았는지다: 비면 보내기가 꺼진 것(개발 기본값)이지만 base는 채운다.
pub(super) fn load_smtp_config(default_from: &str, default_base: &str) -> (SmtpConfig, bool) {
    let var = |k: &str| env::var(k).unwrap_or_default().trim().to_string();
    let host = var("SMTP_HOST");
    let port = match var("SMTP_PORT").parse::<i64>() {
        Ok(p) if p > 0 => p,
        _ => 587,
    };
    let mut from = var("MAIL_FROM");
    if from.is_empty() {
        from = default_from.to_string();
    }
    let mut base = var("APP_BASE_URL").trim_end_matches('/').to_string();
    if base.is_empty() {
        base = default_base.trim_end_matches('/').to_string();
    }
    let ok = !host.is_empty();
    (
        SmtpConfig {
            host,
            from,
            base,
            port,
        },
        ok,
    )
}
