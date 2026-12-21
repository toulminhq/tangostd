//! SMTP 메일 do: 평문, HTML 템플릿, 계정 토큰 메일, 보안 알림(Go `mail` 패키지). SMTP는
//! lettre의 `SmtpConnection`으로 보낸다. 본문 템플릿은 `{name}` 자리표시다(Go는
//! `text/template`·`html/template`의 `{{.name}}`).

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod b_encode;
mod deliver;
mod load_smtp_config;
mod mail_options;
mod query_escape;
mod render_body;
mod send_account_mail;
mod send_email;
mod send_email_request;
mod send_email_response;
mod send_mail;
mod send_security_notice;
mod send_template_email;
mod send_template_email_request;
mod send_template_email_response;
mod smtp_config;

pub use send_account_mail::send_account_mail;
pub use send_email::send_email;
pub use send_email_request::SendEmailRequest;
pub use send_email_response::SendEmailResponse;
pub use send_security_notice::send_security_notice;
pub use send_template_email::send_template_email;
pub use send_template_email_request::SendTemplateEmailRequest;
pub use send_template_email_response::SendTemplateEmailResponse;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "SendEmail",
            FuncEntry {
                func: Func::Do(send_email),
                usage: "
in:
  host: string
  port: int64
  username: string
  password: string
  from: string
  to: string
  subject: string
  body: string
",
            },
        ),
        (
            "SendTemplateEmail",
            FuncEntry {
                func: Func::Do(send_template_email),
                usage: "
in:
  to: string
  subject: string
  template-name: string
  data: any
",
            },
        ),
        (
            "SendAccountMail",
            FuncEntry {
                func: Func::Do(send_account_mail),
                usage: "
in:
  to: string
  token: string
  subject: string
  link-path: string
  body: string
  purpose: string
  default-from: string
  default-base-url: string
out:
  accepted: bool
",
            },
        ),
        (
            "SendSecurityNotice",
            FuncEntry {
                func: Func::Do(send_security_notice),
                usage: "
in:
  to: string
  subject: string
  body: string
  detail: string
  kind: string
  default-from: string
  default-base-url: string
",
            },
        ),
    ]))
});
