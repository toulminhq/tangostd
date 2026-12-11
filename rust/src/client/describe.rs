use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{opt_arg, specs_set, Context, Spec};

use super::browser_of::browser_of;
use super::device_of::device_of;
use super::os_of::os_of;
use super::truncate_utf8::truncate_utf8;
use crate::internal::AnyMap;

/// 요청한 클라이언트를 세션·보안 활동 기록용으로 묘사하는 do(Go `Describe`). 입력 ip와
/// user-agent는 선택이다(없으면 ""). info에 `HashMap<String, Rc<dyn Any>>`를 쓴다. 키는
///
/// - ip: 최대 45바이트
/// - user-agent: 앞뒤 공백을 다듬고 최대 512바이트(UTF-8 경계에서 자름)
/// - browser: Chrome, Edge, Firefox, Safari, Opera, Samsung Internet, curl, Hurl, 또는 ""
/// - os: Windows, macOS, iOS, Android, ChromeOS, Linux, 또는 ""
/// - device-type: desktop, mobile, tablet, 또는 ""
///
/// 흔한 브라우저와 시스템만 알아본다(사용자가 자기 기기를 구분하는 용도이지 정확한 기기 식별이
/// 아니다). GeoIP는 하지 않는다.
pub fn describe(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let ip: String = opt_arg(ctx, specs, "ip")?;
    let ua: String = opt_arg(ctx, specs, "user-agent")?;
    let ua = truncate_utf8(ua.trim(), 512).to_string();
    let os = os_of(&ua);
    let info: AnyMap = [
        ("ip", truncate_utf8(&ip, 45).to_string()),
        ("browser", browser_of(&ua).to_string()),
        ("os", os.to_string()),
        ("device-type", device_of(&ua, os).to_string()),
        ("user-agent", ua),
    ]
    .into_iter()
    .map(|(k, v)| (k.to_string(), Rc::new(v) as Rc<dyn Any>))
    .collect();
    specs_set(ctx, specs, "info", Rc::new(info))
}
