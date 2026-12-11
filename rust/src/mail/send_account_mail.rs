use std::error::Error;
use std::rc::Rc;

use serde_json::json;
use toulmin::{arg, opt_arg, specs_set, Context, Spec};

use super::deliver::deliver;
use super::load_smtp_config::load_smtp_config;
use super::mail_options::mail_options;
use super::query_escape::query_escape;
use super::render_body::render_body;

/// 계정 토큰 메일 do(Go `SendAccountMail`). 입력은 to·token(선택; 둘 중 하나라도 비면 보내지
/// 않는다. 예: 가입하지 않은 주소, 응답은 같다), subject, link-path(토큰 링크가 여는 웹 경로,
/// 예: "/reset-password"), body(템플릿 원문; `{link}` = APP_BASE_URL + link-path + "?token=" +
/// 질의 이스케이프한 token, `{token}`), 선택 입력 purpose(로그 표지), default-from,
/// default-base-url(MAIL_FROM·APP_BASE_URL이 없을 때). SMTP 설정은 SMTP_HOST(비면 보내기 꺼짐),
/// SMTP_PORT, SMTP_USERNAME, SMTP_PASSWORD에서 온다. 언제나 accepted = true를 쓰고, 보내기
/// 실패는 로그로만 남긴다. 필수 입력이 없거나 타입이 틀리거나 템플릿 오류면 오류다.
pub fn send_account_mail(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let to: String = opt_arg(ctx, specs, "to")?;
    let token: String = opt_arg(ctx, specs, "token")?;
    let subject: String = arg(ctx, specs, "subject")?;
    let link_path: String = arg(ctx, specs, "link-path")?;
    let src: String = arg(ctx, specs, "body")?;
    let (purpose, default_from, default_base) = mail_options(ctx, specs, "purpose")?;
    let (cfg, ok) = load_smtp_config(&default_from, &default_base);
    let link = format!("{}{link_path}?token={}", cfg.base, query_escape(&token));
    let body = render_body(&src, &json!({"link": link, "token": token}))?;
    if to.is_empty() || token.is_empty() {
        return specs_set(ctx, specs, "accepted", Rc::new(true));
    }
    if !ok {
        log::info!("mail delivery disabled: SMTP_HOST is not set purpose={purpose}");
        return specs_set(ctx, specs, "accepted", Rc::new(true));
    }
    deliver(&cfg, &to, &subject, &body, &purpose);
    specs_set(ctx, specs, "accepted", Rc::new(true))
}
