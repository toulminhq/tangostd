use std::error::Error;
use std::rc::Rc;

use toulmin::{opt_arg, Context, Spec};

/// SendAccountMail·SendSecurityNotice가 함께 쓰는 선택 입력을 읽는다(Go `mailOptions`):
/// label_name 이름의 로그 표지, default-from, default-base-url. 없으면 "".
pub(super) fn mail_options(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    label_name: &str,
) -> Result<(String, String, String), Box<dyn Error>> {
    let label: String = opt_arg(ctx, specs, label_name)?;
    let default_from: String = opt_arg(ctx, specs, "default-from")?;
    let default_base: String = opt_arg(ctx, specs, "default-base-url")?;
    Ok((label, default_from, default_base))
}
