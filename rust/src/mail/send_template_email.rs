use std::env;
use std::error::Error;
use std::rc::Rc;

use serde_json::Value;
use toulmin::{arg, specs_get, Context, Spec};

use super::b_encode::b_encode;
use super::render_body::render;
use super::send_mail::send_mail;
use crate::internal::to_json;

/// HTML 템플릿 메일 do(Go `SendTemplateEmail`): template-name을 템플릿 원문으로 읽어 선택 입력
/// data(어떤 값이든; 없으면 null)로 채우고 HTML 메일로 보낸다. 템플릿 문법은
/// [`render_body`](super::render_body)의 `{name}` 자리표시이고(Go는 `html/template`), 채운
/// 값은 HTML 이스케이프한다. data는 JSON 값으로 바꿀 수 있어야 한다. SMTP 서버는 환경
/// 변수(SMTP_HOST, SMTP_PORT, SMTP_USERNAME, SMTP_PASSWORD, SMTP_FROM)에서 온다. 출력은
/// 없고, 필수 입력이 없거나 타입이 틀리거나 템플릿·SMTP가 실패하면 오류다.
pub fn send_template_email(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(), Box<dyn Error>> {
    let to: String = arg(ctx, specs, "to")?;
    let subject: String = arg(ctx, specs, "subject")?;
    let template_name: String = arg(ctx, specs, "template-name")?;
    let data = match specs_get(ctx, specs, "data") {
        Some(v) => to_json(v.as_ref())?,
        None => Value::Null,
    };
    let host = env::var("SMTP_HOST").unwrap_or_default();
    let port: i64 = env::var("SMTP_PORT")
        .unwrap_or_default()
        .parse()
        .unwrap_or(0);
    let from = env::var("SMTP_FROM").unwrap_or_default();
    let body = render(&template_name, &data, true)?;
    let msg = format!(
        "From: {from}\r\nTo: {to}\r\nSubject: {}\r\nMIME-Version: 1.0\r\nContent-Type: text/html; charset=\"UTF-8\"\r\n\r\n{body}",
        b_encode(&subject)
    );
    let user = env::var("SMTP_USERNAME").unwrap_or_default();
    let pass = env::var("SMTP_PASSWORD").unwrap_or_default();
    send_mail(&host, port, &user, &pass, &from, &to, msg.as_bytes())
}
