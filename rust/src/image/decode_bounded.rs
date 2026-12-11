use std::error::Error;
use std::io::{Cursor, Write};

use ::image::imageops::FilterType;
use ::image::{DynamicImage, ImageFormat, ImageReader};

use crate::errors::wrap;

/// Thumbnail과 OgImage가 디코딩하는 가장 큰 이미지(가로 × 세로): 4천만 화소(NRGBA로 약
/// 160 MB). 몇 KB의 PNG·GIF가 100000 × 100000 캔버스를 선언할 수 있어, 그대로 디코딩하면
/// 수십 GB를 잡는다(압축 폭탄).
pub(super) const MAX_PIXELS: i64 = 40_000_000;

/// 머리만 먼저 읽어(크기) `MAX_PIXELS`를 넘으면 화소를 풀기 전에 413 `ServiceError`로
/// 거절하고, 아니면 디코딩한다(Go `decodeBounded`).
pub(super) fn decode_bounded(data: &[u8]) -> Result<DynamicImage, Box<dyn Error>> {
    let (w, h) = match png_ihdr_dims(data) {
        Some(d) => d,
        None => ImageReader::new(Cursor::new(data))
            .with_guessed_format()?
            .into_dimensions()?,
    };
    let px = w as i64 * h as i64;
    if px > MAX_PIXELS {
        return Err(Box::new(wrap(
            413,
            "payload_too_large",
            "image too large",
            format!("image: {w}x{h} is {px} pixels, over {MAX_PIXELS}").into(),
        )));
    }
    Ok(ImageReader::new(Cursor::new(data))
        .with_guessed_format()?
        .decode()?)
}

/// PNG면 IHDR의 가로·세로(Go `png.DecodeConfig`처럼 머리만 본다). `image` 크레이트의 PNG
/// `into_dimensions`는 첫 IDAT까지 읽어 화소 없는 폭탄 머리에서 EOF를 내므로 직접 읽는다.
fn png_ihdr_dims(data: &[u8]) -> Option<(u32, u32)> {
    if data.len() < 24 || &data[..8] != b"\x89PNG\r\n\x1a\n" || &data[12..16] != b"IHDR" {
        return None;
    }
    let be = |i: usize| u32::from_be_bytes([data[i], data[i + 1], data[i + 2], data[i + 3]]);
    Some((be(16), be(20)))
}

/// 가운데를 기준으로 w×h를 채우도록 줄이고 자른 뒤 PNG로 인코딩한다(Go
/// `imaging.Fill(…, imaging.Center, imaging.Lanczos)` + `imaging.Encode(…, PNG)`).
pub(super) fn fill_png(src: &DynamicImage, w: u32, h: u32) -> Result<Vec<u8>, Box<dyn Error>> {
    let img = src.resize_to_fill(w, h, FilterType::Lanczos3);
    let mut buf = Cursor::new(Vec::new());
    img.write_to(&mut buf, ImageFormat::Png)?;
    buf.flush()?;
    Ok(buf.into_inner())
}
