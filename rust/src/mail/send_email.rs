use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, opt_arg, Context, Spec};

use super::b_encode::b_encode;
use super::send_mail::send_mail;

/// 평문 메일 do(Go `SendEmail`): SMTP 서버 host:port로 PLAIN 인증해 보낸다. 입력은 host,
/// port(int64), username·password(선택, 없으면 ""), from, to, subject, body. 제목은 출력 가능한
/// ASCII 밖의 글자가 있으면 RFC 2047 B 인코딩하므로 CR/LF로 머리글을 더할 수 없다(to·from은
/// 주소로 읽어 CR/LF를 막는다). 출력은 없고, 입력이 없거나 타입이 틀리거나 SMTP가 실패하면
/// 오류다.
pub fn send_email(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let host: String = arg(ctx, specs, "host")?;
    let port: i64 = arg(ctx, specs, "port")?;
    let username: String = opt_arg(ctx, specs, "username")?;
    let password: String = opt_arg(ctx, specs, "password")?;
    let from: String = arg(ctx, specs, "from")?;
    let to: String = arg(ctx, specs, "to")?;
    let subject: String = arg(ctx, specs, "subject")?;
    let body: String = arg(ctx, specs, "body")?;
    let msg = format!(
        "From: {from}\r\nTo: {to}\r\nSubject: {}\r\n\r\n{body}",
        b_encode(&subject)
    );
    send_mail(
        &host,
        port,
        &username,
        &password,
        &from,
        &to,
        msg.as_bytes(),
    )
}
