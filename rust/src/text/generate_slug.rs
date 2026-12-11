use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, specs_set, Context, Spec};

/// text를 읽어 URL-safe slug(소문자, 하이픈 구분, 음역)를 slug로 쓴다(Go `GenerateSlug`).
pub fn generate_slug(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let text: String = arg(ctx, specs, "text")?;
    specs_set(ctx, specs, "slug", Rc::new(slug::slugify(text)))
}
