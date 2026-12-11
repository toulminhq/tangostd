/// SendTemplateEmail 요청(Go `SendTemplateEmailRequest`).
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct SendTemplateEmailRequest {
    pub to: String,
    pub subject: String,
    pub template_name: String,
}
