use std::error::Error;

use lettre::transport::smtp::authentication::{Credentials, Mechanism};
use lettre::transport::smtp::client::{SmtpConnection, TlsParameters};
use lettre::transport::smtp::commands::{Data, Mail, Rcpt};
use lettre::transport::smtp::extension::ClientId;
use lettre::Address;

/// host:port의 SMTP 서버로 msg를 보낸다(Go `smtp.SendMail(addr, smtp.PlainAuth("", username,
/// password, host), from, []string{to}, msg)`). EHLO localhost, 서버가 알리면 STARTTLS, 그다음
/// PLAIN 인증이다. 암호화되지 않은 연결에서는 localhost(127.0.0.1, ::1)가 아니면 인증하지 않고
/// 오류다(Go `PlainAuth`). 서버가 AUTH를 알리지 않아도 오류다.
///
/// from·to는 lettre `Address`로 읽는다. 그래서 CR/LF뿐 아니라 `user@domain` 꼴이 아닌 주소도
/// 오류다(Go는 CR/LF만 본다).
pub(super) fn send_mail(
    host: &str,
    port: i64,
    username: &str,
    password: &str,
    from: &str,
    to: &str,
    msg: &[u8],
) -> Result<(), Box<dyn Error>> {
    let from: Address = from.parse()?;
    let to: Address = to.parse()?;
    let port = u16::try_from(port).map_err(|_| format!("smtp: invalid port {port}"))?;
    let hello = ClientId::Domain("localhost".into());
    let mut conn = SmtpConnection::connect((host, port), None, &hello, None, None)?;
    if conn.can_starttls() {
        conn.starttls(&TlsParameters::new(host.into())?, &hello)?;
    }
    if !conn.is_encrypted() && !matches!(host, "localhost" | "127.0.0.1" | "::1") {
        conn.abort();
        return Err("unencrypted connection".into());
    }
    conn.auth(
        &[Mechanism::Plain],
        &Credentials::new(username.into(), password.into()),
    )?;
    conn.command(Mail::new(Some(from), vec![]))?;
    conn.command(Rcpt::new(to, vec![]))?;
    conn.command(Data)?;
    conn.message(msg)?;
    conn.quit()?;
    Ok(())
}
