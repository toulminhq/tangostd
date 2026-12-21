use std::error::Error;
use std::io::Cursor;
use std::rc::Rc;

use ::image::{DynamicImage, ImageFormat, ImageReader};
use tangine::{Context, MapContext, Spec};

use super::decode_bounded::{decode_bounded, MAX_PIXELS};
use super::*;
use crate::errors::ServiceError;
use crate::internal::testutil::{get, lit, out};

type DoFn = fn(&dyn Context, &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>>;

fn crc32(data: &[u8]) -> u32 {
    let mut c = !0u32;
    for &b in data {
        c ^= b as u32;
        for _ in 0..8 {
            c = if c & 1 != 0 {
                (c >> 1) ^ 0xEDB8_8320
            } else {
                c >> 1
            };
        }
    }
    !c
}

/// PNG 서명과 width × height 8비트 회색조를 선언하는 IHDR만 있고 화소는 없는 바이트
/// (Go `pngHeader`): 압축 폭탄의 머리 모양.
fn png_header(width: u32, height: u32) -> Vec<u8> {
    let mut b = b"\x89PNG\r\n\x1a\n".to_vec();
    let mut ihdr = vec![0u8; 17];
    ihdr[..4].copy_from_slice(b"IHDR");
    ihdr[4..8].copy_from_slice(&width.to_be_bytes());
    ihdr[8..12].copy_from_slice(&height.to_be_bytes());
    ihdr[12] = 8;
    b.extend_from_slice(&13u32.to_be_bytes());
    b.extend_from_slice(&ihdr);
    b.extend_from_slice(&crc32(&ihdr).to_be_bytes());
    b
}

fn png_of(img: DynamicImage) -> Vec<u8> {
    let mut buf = Cursor::new(Vec::new());
    img.write_to(&mut buf, ImageFormat::Png).unwrap();
    buf.into_inner()
}

fn dims(png: &[u8]) -> (u32, u32) {
    ImageReader::with_format(Cursor::new(png), ImageFormat::Png)
        .into_dimensions()
        .unwrap()
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/image"))
        .unwrap();
}

#[test]
fn test_decode_bounded() {
    let bomb = png_header(100000, 100000);
    for f in [thumbnail as DoFn, og_image as DoFn] {
        let err = f(
            &MapContext::new(),
            &[lit("data", bomb.clone()), out("data", &["out"])],
        )
        .unwrap_err();
        let se = err.downcast_ref::<ServiceError>();
        assert!(se.is_some_and(|s| s.status == 413), "bomb: {err}");
    }
    assert!(
        decode_bounded(&png_header((MAX_PIXELS / 1000 + 1) as u32, 1000)).is_err(),
        "one row over the limit: want error"
    );
    let img = decode_bounded(&png_of(DynamicImage::new_luma8(300, 200))).unwrap();
    assert_eq!(img.width(), 300);
    assert!(
        decode_bounded(b"not an image").is_err(),
        "garbage: want error"
    );
}

fn check_resize(f: DoFn, w: u32, h: u32) {
    let src = png_of(DynamicImage::new_rgba8(40, 30));
    let ctx = MapContext::new();
    f(&ctx, &[lit("data", src), out("data", &["o"])]).unwrap();
    assert_eq!(dims(&get::<Vec<u8>>(&ctx, "o").unwrap()), (w, h));
    assert!(f(&ctx, &[]).is_err(), "missing data: want error");
    assert!(
        f(&ctx, &[lit("data", b"not an image".to_vec())]).is_err(),
        "bad image: want error"
    );
}

#[test]
fn test_thumbnail() {
    check_resize(thumbnail, 200, 200);
}

#[test]
fn test_og_image() {
    check_resize(og_image, 1200, 630);
}
