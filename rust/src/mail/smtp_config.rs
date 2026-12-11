/// [`load_smtp_config`](super::load_smtp_config::load_smtp_config)가 읽은 SMTP 서버, 보내는
/// 주소, 웹 기준 주소(Go `smtpConfig`). 사용자 이름과 비밀번호는 보낼 때만 읽는다.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub(super) struct SmtpConfig {
    pub(super) host: String,
    pub(super) from: String,
    pub(super) base: String,
    pub(super) port: i64,
}
