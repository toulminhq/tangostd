use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::add_cookie::add_cookie;
use super::read_cookie::read_cookie;

/// 응답에 Set-Cookie 하나를 더하는 do(Go `Cookie`). 앞뒤에 어떤 응답 종류 do가 돌아도 남는다:
///
/// ```text
/// {name: "sid", value: 맥락["sess"]["token"], max-age: 86400} 로 `response`.`Cookie` 한다
/// ```
///
/// 입력: name(string, 필수), value(string), max-age(int64 초; 0이나 없음 = 세션 쿠키, 음수 =
/// 지우기 — `clear_cookie` 참고), path(기본 "/"), domain(기본 호스트 전용), secure와
/// http-only(bool, 기본 true — TANGDOWN에는 bool 리터럴이 없으니 끄려면 ctx에서 bool을 읽는다),
/// same-site("lax" 기본, "strict", "none"; none은 secure가 있어야 한다). 기본값은 tangstd
/// auth의 세션 쿠키를 따른다.
pub fn cookie(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let c = read_cookie(ctx, specs)?;
    add_cookie(ctx, c);
    Ok(())
}
