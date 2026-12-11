use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::arg_num::{arg_num, err_as_evidence};
use super::spec_of::spec_of;
use super::MinPostsSpec;

/// 입력 post-count가 최소 글 수 이상이면 +1, 아니면 -1(Go `HasMinPosts`). 최소값은 specs 어디든
/// 있는 `MinPostsSpec`, 없으면 min-posts 입력이다. 두 수는 `i64`·`isize`·`f64`를 받는다. 입력이
/// 없거나 형이 틀리면 -1이고 그 오류가 증거다. Moderator에서는 post-count를 작성자에 묶는다:
/// `InSpec{name: "post-count", path: ["author", "PostCount"]}`.
pub fn has_min_posts(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let count = arg_num(ctx, specs, "post-count")?;
        let min_posts = match spec_of::<MinPostsSpec>(specs) {
            Some(mp) => mp.min_posts as f64,
            None => arg_num(ctx, specs, "min-posts")?,
        };
        if count < min_posts {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
