/// SendEmail 요청(Go `SendEmailRequest`).
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct SendEmailRequest {
    /// SMTP 호스트(예: smtp.gmail.com).
    pub host: String,
    /// SMTP 포트(예: 587).
    pub port: i64,
    pub username: String,
    pub password: String,
    pub from: String,
    pub to: String,
    pub subject: String,
    /// 평문.
    pub body: String,
}
