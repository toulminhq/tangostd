use std::error::Error;
use std::rc::Rc;

use totp_rs::Secret;
use tangine::{arg, specs_set, Context, Spec};

/// TOTP 시크릿과 QR 프로비저닝 URL을 만드는 do(Go `GenerateOTP`). issuer와 account-name을 읽어
/// secret(20바이트 난수의 base32, 채움 없음)과 url(QR 코드용 `otpauth://totp/...`)을 쓴다.
/// issuer나 account-name이 비면 Go `pquerna/otp`와 같은 글("Issuer must be set",
/// "AccountName must be set")의 오류다. url은 pquerna/otp처럼 SHA1, 6자리, 30초다.
pub fn generate_otp(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let issuer: String = arg(ctx, specs, "issuer")?;
    let account_name: String = arg(ctx, specs, "account-name")?;
    if issuer.is_empty() {
        return Err("Issuer must be set".into());
    }
    if account_name.is_empty() {
        return Err("AccountName must be set".into());
    }
    let mut raw = vec![0u8; 20];
    rand::fill(&mut raw[..]);
    let secret = Secret::from(raw).to_base32();
    let url = format!(
        "otpauth://totp/{}?algorithm=SHA1&digits=6&issuer={}&period=30&secret={}",
        escape(&format!("{issuer}:{account_name}"), false),
        escape(&issuer, true),
        escape(&secret, true),
    );
    specs_set(ctx, specs, "secret", Rc::new(secret))?;
    specs_set(ctx, specs, "url", Rc::new(url))
}

/// Go `net/url`의 경로 이스케이프. `segment`면 `url.PathEscape`(경로 조각: `/ ; , ?`도 이스케이프),
/// 아니면 `URL.EscapedPath`(경로 전체: `?`만 이스케이프)다. 영숫자와 `- _ . ~`, 그리고
/// `$ & + , / : ; = ? @` 중 이스케이프하지 않는 것은 그대로 두고, 나머지 바이트는 `%XX`다.
fn escape(s: &str, segment: bool) -> String {
    let mut out = String::with_capacity(s.len());
    for &b in s.as_bytes() {
        let keep = match b {
            b'a'..=b'z' | b'A'..=b'Z' | b'0'..=b'9' | b'-' | b'_' | b'.' | b'~' => true,
            b'$' | b'&' | b'+' | b':' | b'=' | b'@' => true,
            b'/' | b';' | b',' => !segment,
            _ => false,
        };
        if keep {
            out.push(b as char);
        } else {
            out.push_str(&format!("%{b:02X}"));
        }
    }
    out
}
