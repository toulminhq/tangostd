use std::error::Error;
use std::rc::Rc;

use tangine::{opt_arg, Context, Spec};

/// 이름마다 선택 string 입력을 읽는다(없으면 ""). 처음 만난 다른 형의 입력이 오류다.
/// Go는 이름→값 맵을 돌려주고, 여기서는 `names`와 같은 순서의 배열이다.
pub(super) fn opt_strings<const N: usize>(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    names: [&str; N],
) -> Result<[String; N], Box<dyn Error>> {
    let mut out: [String; N] = std::array::from_fn(|_| String::new());
    for (o, name) in out.iter_mut().zip(names) {
        *o = opt_arg(ctx, specs, name)?;
    }
    Ok(out)
}
