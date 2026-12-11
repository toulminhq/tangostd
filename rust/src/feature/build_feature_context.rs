use std::rc::Rc;

use toulmin::{Context, MapContext};

use super::UserContext;

/// 기능 이름과 사용자 사실을 정해진 키로 ctx에 넣는다(Go `buildFeatureContext`).
pub(super) fn build_feature_context(name: &str, uc: &UserContext) -> Rc<dyn Context> {
    let ctx = MapContext::new();
    ctx.set("featureName", Rc::new(name.to_string()));
    ctx.set("user", uc.user.clone());
    ctx.set("id", Rc::new(uc.id.clone()));
    ctx.set("region", Rc::new(uc.region.clone()));
    ctx.set("attributes", Rc::new(uc.attributes.clone()));
    Rc::new(ctx)
}
