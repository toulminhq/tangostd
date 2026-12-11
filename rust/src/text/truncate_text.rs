use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, opt_arg, specs_set, Context, Spec};

/// text, max-length(글자 수), 선택 suffix(기본 "...")를 읽어 truncated를 쓴다
/// (Go `TruncateText`). max-length 글자 이하면 그대로, 넘으면 max-length 글자로 자르고
/// suffix를 붙인다. 음수 max-length는 오류다.
pub fn truncate_text(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let text: String = arg(ctx, specs, "text")?;
    let max_length: i64 = arg(ctx, specs, "max-length")?;
    if max_length < 0 {
        return Err(format!("text: max-length must not be negative, got {max_length}").into());
    }
    let mut suffix: String = opt_arg(ctx, specs, "suffix")?;
    if suffix.is_empty() {
        suffix = "...".into();
    }
    let runes: Vec<char> = text.chars().collect();
    if runes.len() as i64 <= max_length {
        return specs_set(ctx, specs, "truncated", Rc::new(text));
    }
    let cut: String = runes[..max_length as usize].iter().collect();
    specs_set(ctx, specs, "truncated", Rc::new(cut + &suffix))
}
