use std::error::Error;
use std::rc::Rc;

use tangine::{arg, specs_set, Context, Spec};

/// html을 읽어 사용자 글용 정책으로 정리한 결과(스크립트·이벤트 처리기·위험 속성 제거)를
/// sanitized로 쓴다(Go `SanitizeHTML`, bluemonday UGCPolicy → ammonia 기본 정책).
pub fn sanitize_html(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let html: String = arg(ctx, specs, "html")?;
    specs_set(ctx, specs, "sanitized", Rc::new(ammonia::clean(&html)))
}
