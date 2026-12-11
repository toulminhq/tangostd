use std::any::Any;
use std::error::Error;
use std::rc::Rc;
use std::time::{SystemTime, UNIX_EPOCH};

use totp_rs::Builder;
use toulmin::{arg, Context, Spec};

/// TOTP 코드가 시크릿과 맞는지 검증하는 rule(Go `VerifyOTP`). code(사용자의 6자리 코드)와
/// secret(저장된 base32 시크릿)을 읽어 지금 맞는 코드면 +1, 아니면 -1과 증거 "invalid OTP code".
/// 입력이 없거나 형이 틀려도 -1이고 증거는 그 입력 오류의 글이다. 증거는 오류 글(`String`)이다.
/// 검증은 pquerna/otp `totp.Validate`와 같다: SHA1, 6자리, 30초, 앞뒤 한 칸 허용. 시크릿은 앞뒤
/// 공백을 다듬고 대문자로 바꾸며 '=' 채움이 없어도 된다.
pub fn verify_otp(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let fail = |msg: String| -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
        Ok((-1.0, Some(Rc::new(msg))))
    };
    let code: String = match arg(ctx, specs, "code") {
        Ok(c) => c,
        Err(e) => return fail(e.to_string()),
    };
    let secret: String = match arg(ctx, specs, "secret") {
        Ok(s) => s,
        Err(e) => return fail(e.to_string()),
    };
    let now = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0);
    if !valid(code.trim(), &secret, now) {
        return fail("invalid OTP code".to_string());
    }
    Ok((1.0, None))
}

/// `code`가 시각 `now`(유닉스 초)에 `secret`의 TOTP와 맞는지. 시크릿이 base32가 아니거나 코드가
/// 6자리가 아니면 false(Go `totp.Validate`도 그 오류를 false로 접는다).
fn valid(code: &str, secret: &str, now: u64) -> bool {
    let Some(key) = decode_base32(secret) else {
        return false;
    };
    if code.len() != 6 {
        return false;
    }
    let totp = Builder::new().with_secret(key).build_noncompliant();
    totp.check(code, now).is_some()
}

/// pquerna/otp의 시크릿 풀기: 앞뒤 공백을 다듬고 8의 배수가 되게 '='를 채운 뒤 대문자로 바꿔
/// Go `base32.StdEncoding`으로 푼다. 줄바꿈 문자는 Go처럼 건너뛴다.
fn decode_base32(secret: &str) -> Option<Vec<u8>> {
    let mut s = secret.trim().to_uppercase();
    if !s.len().is_multiple_of(8) {
        s.push_str(&"=".repeat(8 - s.len() % 8));
    }
    let s: Vec<u8> = s.bytes().filter(|&b| b != b'\r' && b != b'\n').collect();
    if !s.len().is_multiple_of(8) {
        return None;
    }
    let mut out = Vec::with_capacity(s.len() / 8 * 5);
    let groups = s.len() / 8;
    for (gi, group) in s.chunks(8).enumerate() {
        let pad = group.iter().rev().take_while(|&&b| b == b'=').count();
        if pad > 0 && gi + 1 != groups {
            return None;
        }
        // 채움 수마다 남는 바이트 수(Go: 1, 3, 4, 6만 된다).
        let keep = match pad {
            0 => 5,
            1 => 4,
            3 => 3,
            4 => 2,
            6 => 1,
            _ => return None,
        };
        let mut acc: u64 = 0;
        for &b in &group[..8 - pad] {
            let v = match b {
                b'A'..=b'Z' => b - b'A',
                b'2'..=b'7' => b - b'2' + 26,
                _ => return None,
            };
            acc = (acc << 5) | v as u64;
        }
        acc <<= 5 * pad as u64;
        let bytes = acc.to_be_bytes();
        out.extend_from_slice(&bytes[3..3 + keep]);
    }
    Some(out)
}
