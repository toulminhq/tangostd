use std::env;

use super::b_encode::b_encode;
use super::send_mail::send_mail;
use super::smtp_config::SmtpConfig;

/// 평문 메일을 보낸다(Go `deliver`; 제목은 UTF-8 B 인코딩, SMTP_USERNAME·SMTP_PASSWORD로 PLAIN
/// 인증). 실패는 kind와 함께 `log::error!`로 남기고 돌려주지 않아, 응답으로 주소가 있는지나
/// 보내기가 됐는지 알 수 없다. 본문은 남기지 않는다.
pub(super) fn deliver(cfg: &SmtpConfig, to: &str, subject: &str, body: &str, kind: &str) {
    if cfg.host.is_empty() {
        log::info!("mail delivery disabled: SMTP_HOST is not set kind={kind}");
        return;
    }
    let msg = format!(
        "From: {}\r\nTo: {}\r\nSubject: {}\r\n\r\n{}",
        cfg.from,
        to,
        b_encode(subject),
        body
    );
    let user = env::var("SMTP_USERNAME").unwrap_or_default();
    let pass = env::var("SMTP_PASSWORD").unwrap_or_default();
    if let Err(_err) = send_mail(
        &cfg.host,
        cfg.port,
        &user,
        &pass,
        &cfg.from,
        to,
        msg.as_bytes(),
    ) {
        log::error!("mail delivery failed kind={kind}");
    }
}
