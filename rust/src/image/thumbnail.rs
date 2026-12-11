use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, specs_set, Context, Spec};

use super::decode_bounded::{decode_bounded, fill_png};

/// data(이미지 바이트: JPEG, PNG, GIF, …)를 읽어 200x200 PNG(가운데 크롭, Lanczos)를
/// data로 쓴다(Go `Thumbnail`). 디코딩·인코딩할 수 없거나 `MAX_PIXELS`를 넘으면(413)
/// 실패한다.
pub fn thumbnail(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let data: Vec<u8> = arg(ctx, specs, "data")?;
    let src = decode_bounded(&data)?;
    specs_set(ctx, specs, "data", Rc::new(fill_png(&src, 200, 200)?))
}
