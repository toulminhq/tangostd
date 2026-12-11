use std::rc::Rc;

use toulmin::{MapContext, Spec};

use super::*;
use crate::internal::testutil::{get, lit, out};

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/text"))
        .unwrap();
}

#[test]
fn test_generate_slug() {
    let ctx = MapContext::new();
    generate_slug(
        &ctx,
        &[lit("text", "Hello World".to_string()), out("slug", &["s"])],
    )
    .unwrap();
    assert_eq!(get::<String>(&ctx, "s").unwrap(), "hello-world");
    assert!(
        generate_slug(&ctx, &[]).is_err(),
        "missing text: want error"
    );
}

#[test]
fn test_sanitize_html() {
    let ctx = MapContext::new();
    sanitize_html(
        &ctx,
        &[
            lit(
                "html",
                r#"<p onclick="x()">hi</p><script>evil()</script>"#.to_string(),
            ),
            out("sanitized", &["h"]),
        ],
    )
    .unwrap();
    assert_eq!(get::<String>(&ctx, "h").unwrap(), "<p>hi</p>");
    assert!(
        sanitize_html(&ctx, &[]).is_err(),
        "missing html: want error"
    );
}

#[test]
fn test_truncate_text() {
    for (text, max, suffix, want) in [
        ("긴 문장입니다", 3i64, None, "긴 문..."),
        ("긴 문장입니다", 3, Some("…"), "긴 문…"),
        ("짧다", 5, None, "짧다"),
    ] {
        let ctx = MapContext::new();
        let mut s: Vec<Rc<dyn Spec>> = vec![
            lit("text", text.to_string()),
            lit("max-length", max),
            out("truncated", &["t"]),
        ];
        if let Some(x) = suffix {
            s.push(lit("suffix", x.to_string()));
        }
        truncate_text(&ctx, &s).unwrap();
        assert_eq!(get::<String>(&ctx, "t").unwrap(), want, "{text}/{max}");
    }
    let text = || lit("text", "abc".to_string());
    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![text()],
        vec![text(), lit("max-length", -1i64)],
        vec![text(), lit("max-length", 1i64), lit("suffix", 1i64)],
    ];
    for (i, s) in bad.iter().enumerate() {
        assert!(
            truncate_text(&MapContext::new(), s).is_err(),
            "case {i}: want error"
        );
    }
}
