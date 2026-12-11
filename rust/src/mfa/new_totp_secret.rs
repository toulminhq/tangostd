use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, specs_set, Context, Spec};

use super::consts::{TOTP_DIGITS, TOTP_PERIOD};
use super::encodings::b32;
use super::encrypt_secret::encrypt_secret;
use super::key_inputs::key_inputs;
use super::url_escape::{path_escape, query_escape};

/// do(Go `NewTotpSecret`). 입력: user-id(int64, > 0), account-name(인증 앱에 보이는 이름,
/// 예: 이메일), issuer(otpauth URI의 앱 이름), key-env, domain. 20바이트 난수를 뽑아 쓴다:
///
/// - secret: 채움 없는 base32. 응답에서 한 번만 보여 준다.
/// - secret-enc: `"v1:"` + base64(nonce ‖ AES-256-GCM 암호문), AAD는 user-id에 묶임. 저장한다.
/// - otpauth-uri: `otpauth://totp/<issuer>:<account-name>?algorithm=SHA1&digits=6&issuer&period=30&secret`
///
/// 0 이하 user-id, 없거나 잘못된 마스터 키는 오류다.
pub fn new_totp_secret(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let user_id: i64 = arg(ctx, specs, "user-id")?;
    let account_name: String = arg(ctx, specs, "account-name")?;
    let issuer: String = arg(ctx, specs, "issuer")?;
    let (key_env, domain) = key_inputs(ctx, specs)?;
    if user_id <= 0 {
        return Err("mfa: user id required".into());
    }
    let mut raw = [0u8; 20];
    rand::fill(&mut raw);
    let enc = encrypt_secret(&key_env, &domain, user_id, &raw)?;
    let secret = b32(&raw);
    // Go url.Values.Encode: 키 순서로 정렬.
    let query = [
        ("algorithm", "SHA1".to_string()),
        ("digits", TOTP_DIGITS.to_string()),
        ("issuer", issuer.clone()),
        ("period", TOTP_PERIOD.to_string()),
        ("secret", secret.clone()),
    ]
    .iter()
    .map(|(k, v)| format!("{k}={}", query_escape(v)))
    .collect::<Vec<_>>()
    .join("&");
    let uri = format!(
        "otpauth://totp/{}?{query}",
        path_escape(&format!("{issuer}:{account_name}"))
    );
    specs_set(ctx, specs, "secret", Rc::new(secret))?;
    specs_set(ctx, specs, "secret-enc", Rc::new(enc))?;
    specs_set(ctx, specs, "otpauth-uri", Rc::new(uri))
}
