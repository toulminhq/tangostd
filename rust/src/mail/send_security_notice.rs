use std::error::Error;
use std::rc::Rc;

use serde_json::json;
use toulmin::{arg, opt_arg, Context, Spec};

use super::deliver::deliver;
use super::load_smtp_config::load_smtp_config;
use super::mail_options::mail_options;
use super::render_body::render_body;

/// 토큰 없는 보안 알림 do(Go `SendSecurityNotice`; 예: 옛 주소로 보내는 "이메일이 바뀌었습니다").
/// 입력은 to(선택; 비면 보내지 않는다), subject, body(템플릿 원문; `{base}` = APP_BASE_URL,
/// `{detail}`), 선택 입력 detail, kind(로그 표지), default-from, default-base-url. SMTP 설정은
/// SendAccountMail과 같다. 출력은 없고 보내기 실패는 로그로만 남긴다. 필수 입력이 없거나
/// 타입이 틀리거나 템플릿 오류면 오류다.
pub fn send_security_notice(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(), Box<dyn Error>> {
    let to: String = opt_arg(ctx, specs, "to")?;
    let subject: String = arg(ctx, specs, "subject")?;
    let src: String = arg(ctx, specs, "body")?;
    let detail: String = opt_arg(ctx, specs, "detail")?;
    let (kind, default_from, default_base) = mail_options(ctx, specs, "kind")?;
    let (cfg, ok) = load_smtp_config(&default_from, &default_base);
    let body = render_body(&src, &json!({"base": cfg.base, "detail": detail}))?;
    if to.is_empty() {
        return Ok(());
    }
    if !ok {
        log::info!("mail delivery disabled: SMTP_HOST is not set kind={kind}");
        return Ok(());
    }
    deliver(&cfg, &to, &subject, &body, &kind);
    Ok(())
}
