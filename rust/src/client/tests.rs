use std::rc::Rc;

use super::browser_of::browser_of;
use super::device_of::device_of;
use super::os_of::os_of;
use super::truncate_utf8::truncate_utf8;
use super::*;
use crate::internal::testutil::{at, ctx_of, get, lit, out};
use crate::internal::AnyMap;

/// (ua, browser, os, device) 표본(Go `uaSamples`).
const UA_SAMPLES: [(&str, &str, &str, &str); 15] = [
    ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "Windows", "desktop"),
    ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 Edg/131.0.0.0", "Edge", "Windows", "desktop"),
    ("Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Safari/605.1.15", "Safari", "macOS", "desktop"),
    ("Mozilla/5.0 (X11; Linux x86_64; rv:133.0) Gecko/20100101 Firefox/133.0", "Firefox", "Linux", "desktop"),
    ("Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Mobile/15E148 Safari/604.1", "Safari", "iOS", "mobile"),
    ("Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) CriOS/131.0.6778.73 Mobile/15E148 Safari/604.1", "Chrome", "iOS", "mobile"),
    ("Mozilla/5.0 (iPad; CPU OS 17_0 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/17.0 Mobile/15E148 Safari/604.1", "Safari", "iOS", "tablet"),
    ("Mozilla/5.0 (Linux; Android 14; SM-S928N) AppleWebKit/537.36 (KHTML, like Gecko) SamsungBrowser/26.0 Chrome/122.0.0.0 Mobile Safari/537.36", "Samsung Internet", "Android", "mobile"),
    ("Mozilla/5.0 (Linux; Android 13; SM-X710) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "Android", "tablet"),
    ("Mozilla/5.0 (X11; CrOS x86_64 14541.0.0) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "ChromeOS", "desktop"),
    ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 OPR/115.0.0.0", "Opera", "Windows", "desktop"),
    ("hurl/6.0.0", "Hurl", "", ""),
    ("curl/8.5.0", "curl", "", ""),
    ("", "", "", ""),
    ("something-unknown", "", "", ""),
];

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/client"))
        .unwrap();
}

#[test]
fn test_browser_of() {
    for (ua, browser, _, _) in UA_SAMPLES {
        assert_eq!(browser_of(ua), browser, "{ua:?}");
    }
}

#[test]
fn test_os_of() {
    for (ua, _, os, _) in UA_SAMPLES {
        assert_eq!(os_of(ua), os, "{ua:?}");
    }
}

#[test]
fn test_device_of() {
    for (ua, _, os, device) in UA_SAMPLES {
        assert_eq!(device_of(ua, os), device, "{ua:?}");
    }
}

#[test]
fn test_truncate_utf8() {
    assert_eq!(truncate_utf8("abc", 5), "abc");
    assert_eq!(truncate_utf8("abcdef", 3), "abc");
    let long = "가".repeat(300); // 900바이트, 글자당 3바이트
    let got = truncate_utf8(&long, 512);
    assert_eq!(got.len(), 510);
    assert!(long.starts_with(got));
}

fn info_field(info: &AnyMap, k: &str) -> String {
    info[k].downcast_ref::<String>().cloned().unwrap()
}

fn session_info(ctx: &dyn tangine::Context) -> AnyMap {
    let session = get::<AnyMap>(ctx, "session").expect("session");
    session["client"]
        .downcast_ref::<AnyMap>()
        .cloned()
        .expect("client")
}

#[test]
fn test_describe() {
    let sample = UA_SAMPLES[4].0;
    let client: AnyMap = [
        ("ip", "1".repeat(60)),
        ("user-agent", format!("  {sample} ")),
    ]
    .into_iter()
    .map(|(k, v)| (k.to_string(), Rc::new(v) as Rc<dyn std::any::Any>))
    .collect();
    let ctx = ctx_of(vec![("client", Rc::new(client))]);
    let o = out("info", &["session", "client"]);
    describe(
        &ctx,
        &[
            at("ip", &["client", "ip"]),
            at("user-agent", &["client", "user-agent"]),
            o.clone(),
        ],
    )
    .unwrap();
    let info = session_info(&ctx);
    assert_eq!(info_field(&info, "ip").len(), 45);
    assert_eq!(info_field(&info, "user-agent"), sample);
    assert_eq!(info_field(&info, "browser"), "Safari");
    assert_eq!(info_field(&info, "os"), "iOS");
    assert_eq!(info_field(&info, "device-type"), "mobile");

    describe(&ctx, &[o]).unwrap();
    let info = session_info(&ctx);
    assert_eq!(info_field(&info, "ip"), "");
    assert_eq!(info_field(&info, "browser"), "");
    assert_eq!(info_field(&info, "device-type"), "");

    assert!(
        describe(&ctx, &[lit("ip", 1i64)]).is_err(),
        "expected ip type error"
    );
    assert!(
        describe(&ctx, &[lit("user-agent", 1i64)]).is_err(),
        "expected user-agent type error"
    );
}
