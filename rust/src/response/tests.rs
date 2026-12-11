use std::any::Any;
use std::collections::HashMap;
use std::rc::Rc;

use toulmin::{Context, MapContext, Spec};

use super::add_cookie::add_cookie;
use super::content_type_of::content_type_of;
use super::has_dot_dot::has_dot_dot;
use super::is_redirect_status::is_redirect_status;
use super::opt_bool::opt_bool;
use super::opt_strings::opt_strings;
use super::parse_same_site::parse_same_site;
use super::read_cookie::read_cookie;
use super::read_file_data::read_file_data;
use super::set_kind::set_kind;
use super::*;
use crate::internal::testutil::{at, lit, out};
use crate::internal::{is_nil, AnyMap};

fn s(v: &str) -> String {
    v.to_string()
}

fn got(ctx: &dyn Context) -> Value {
    from(ctx).unwrap()
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/response"))
        .unwrap();
}

#[test]
fn test_add_cookie() {
    let ctx = MapContext::new();
    let named = |n: &str| Cookie {
        name: n.into(),
        ..Default::default()
    };
    add_cookie(&ctx, named("a"));
    let before = got(&ctx);
    add_cookie(&ctx, named("b"));
    let after = got(&ctx);
    assert!(before.cookies.len() == 1 && after.cookies.len() == 2 && after.cookies[1].name == "b");
}

#[test]
fn test_clear_cookie() {
    let ctx = MapContext::new();
    clear_cookie(&ctx, &[lit("name", s("sid"))]).unwrap();
    clear_cookie(
        &ctx,
        &[
            lit("name", s("r")),
            lit("path", s("/auth")),
            lit("domain", s("ex.com")),
        ],
    )
    .unwrap();
    let base = Cookie {
        max_age: -1,
        secure: true,
        http_only: true,
        same_site: SameSite::Lax,
        ..Default::default()
    };
    let want = vec![
        Cookie {
            name: s("sid"),
            path: s("/"),
            ..base.clone()
        },
        Cookie {
            name: s("r"),
            path: s("/auth"),
            domain: s("ex.com"),
            ..base
        },
    ];
    let v = got(&ctx);
    assert!(v.cookies == want && v.kind == Kind::Unset, "{v:?}");
    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![lit("name", s(""))],
        vec![lit("name", s("a")), lit("path", 1i64)],
    ];
    for (i, sp) in bad.iter().enumerate() {
        assert!(clear_cookie(&ctx, sp).is_err(), "bad {i}: want error");
    }
}

#[test]
fn test_content_type_of() {
    assert!(content_type_of("a.json").starts_with("application/json"));
    assert_eq!(content_type_of("noext"), "application/octet-stream");
}

#[test]
fn test_cookie() {
    let ctx = MapContext::new();
    no_content(&ctx, &[]).unwrap();
    for n in ["a", "b"] {
        cookie(&ctx, &[lit("name", s(n))]).unwrap();
    }
    let v = got(&ctx);
    assert!(v.kind == Kind::NoContent && v.cookies.len() == 2 && v.cookies[1].name == "b");
    assert!(cookie(&ctx, &[]).is_err());
}

#[test]
fn test_file() {
    let ctx = MapContext::new();
    file(
        &ctx,
        &[lit("content", s("hi")), lit("filename", s("a.txt"))],
    )
    .unwrap();
    let v = got(&ctx);
    assert!(
        v.kind == Kind::File
            && v.status == 0
            && v.file.content == b"hi"
            && v.file.disposition == "attachment",
        "{v:?}"
    );
    assert!(file(&ctx, &[]).is_err());
}

#[test]
fn test_from() {
    let ctx = MapContext::new();
    assert!(from(&ctx).is_none(), "empty ctx");
    ctx.set(CTX_KEY, Rc::new(AnyMap::new()));
    assert!(from(&ctx).is_none(), "other value");
    ctx.set(
        CTX_KEY,
        Rc::new(Value {
            kind: Kind::Json,
            ..Default::default()
        }),
    );
    assert_eq!(from(&ctx).map(|v| v.kind), Some(Kind::Json));
}

#[test]
fn test_has_dot_dot() {
    let cases = [
        ("uploads/../../etc/passwd", true),
        ("../secret", true),
        ("uploads\\..\\secret", true),
        ("/abs/..", true),
        ("uploads/a..b.txt", false),
        ("uploads/report.pdf", false),
        ("/var/data/x.csv", false),
    ];
    for (path, bad) in cases {
        assert_eq!(has_dot_dot(path), bad, "has_dot_dot({path:?})");
        let err = file(&MapContext::new(), &[lit("path", s(path))]);
        assert_eq!(err.is_err(), bad, "file({path:?})");
    }
}

#[test]
fn test_header() {
    let ctx = MapContext::new();
    let h = |n: &str, v: &str| -> Vec<Rc<dyn Spec>> { vec![lit("name", s(n)), lit("value", s(v))] };
    header(&ctx, &h("x-a", "1")).unwrap();
    let before = got(&ctx);
    redirect(&ctx, &[lit("location", s("/"))]).unwrap();
    header(&ctx, &h("X-A", "2")).unwrap();
    let v = got(&ctx);
    assert!(
        v.kind == Kind::Redirect
            && v.headers["X-A"] == vec![s("1"), s("2")]
            && before.headers["X-A"].len() == 1,
        "{v:?} {before:?}"
    );
    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![vec![], h("", "v"), vec![lit("name", s("n"))]];
    for (i, sp) in bad.iter().enumerate() {
        assert!(header(&ctx, sp).is_err(), "bad {i}: want error");
    }
}

#[test]
fn test_is_redirect_status() {
    for (st, want) in [
        (301, true),
        (302, true),
        (303, true),
        (307, true),
        (308, true),
        (300, false),
        (304, false),
        (200, false),
    ] {
        assert_eq!(is_redirect_status(st), want, "{st}");
    }
}

#[test]
fn test_json_status() {
    let ctx = MapContext::new();
    let mut body = AnyMap::new();
    body.insert(s("job"), Rc::new(s("j1")) as Rc<dyn Any>);
    json_status(&ctx, &[lit("status", 202i64), lit("body", body)]).unwrap();
    let v = got(&ctx);
    let b = v.body.as_ref().unwrap();
    assert!(v.kind == Kind::Json && v.status == 202 && b.len() == 1);
    assert_eq!(b["job"].downcast_ref::<String>().unwrap(), "j1");

    json_status(&ctx, &[lit("status", 201i64)]).unwrap();
    let v = got(&ctx);
    assert!(
        v.status == 201 && v.body.as_ref().is_some_and(|b| b.is_empty()),
        "no body: {v:?}"
    );

    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![lit("status", 99i64)],
        vec![lit("status", 600i64)],
        vec![lit("status", 200i64), lit("body", s("x"))],
    ];
    for (i, sp) in bad.iter().enumerate() {
        assert!(json_status(&ctx, sp).is_err(), "bad {i}: want error");
    }
}

#[test]
fn test_json() {
    let ctx = MapContext::new();
    let mut user = AnyMap::new();
    user.insert(s("id"), Rc::new(7i64));
    user.insert(s("email"), Rc::new(s("a@b.c")));
    ctx.set("user", Rc::new(user));
    header(&ctx, &[lit("name", s("X-A")), lit("value", s("1"))]).unwrap();
    let specs = [
        at("user", &["user"]),
        at("id", &["user", "id"]),
        lit("access_token", s("tok")),
        lit("total", 3i64),
        at("missing", &["nope"]),
        out("x", &["x"]),
    ];
    json(&ctx, &specs).unwrap();
    let v = got(&ctx);
    let b = v.body.as_ref().unwrap();
    assert!(v.kind == Kind::Json && v.status == 0 && v.headers["X-A"] == vec![s("1")]);
    assert_eq!(b.len(), 5);
    let u = b["user"].downcast_ref::<AnyMap>().unwrap();
    assert_eq!(u["id"].downcast_ref::<i64>(), Some(&7));
    assert_eq!(u["email"].downcast_ref::<String>().unwrap(), "a@b.c");
    assert_eq!(b["id"].downcast_ref::<i64>(), Some(&7));
    assert_eq!(b["access_token"].downcast_ref::<String>().unwrap(), "tok");
    assert_eq!(b["total"].downcast_ref::<i64>(), Some(&3));
    assert!(is_nil(b["missing"].as_ref()));
    assert!(ctx.get("x").is_none(), "outputs must be ignored");

    json(&ctx, &[]).unwrap();
    assert!(got(&ctx).body.is_some_and(|b| b.is_empty()), "empty");
}

#[test]
fn test_no_content() {
    let ctx = MapContext::new();
    cookie(&ctx, &[lit("name", s("a"))]).unwrap();
    json(&ctx, &[lit("x", s("1"))]).unwrap();
    no_content(&ctx, &[]).unwrap();
    let v = got(&ctx);
    assert!(
        v.kind == Kind::NoContent && v.status == 204 && v.body.is_none() && v.cookies.len() == 1
    );
}

#[test]
fn test_opt_bool() {
    let ctx = MapContext::new();
    assert!(opt_bool(&ctx, &[], "s", true).unwrap(), "missing");
    assert!(
        !opt_bool(&ctx, &[lit("s", false)], "s", true).unwrap(),
        "false"
    );
    assert!(
        opt_bool(&ctx, &[lit("s", s("no"))], "s", true).is_err(),
        "want type error"
    );
}

#[test]
fn test_opt_strings() {
    let ctx = MapContext::new();
    let got = opt_strings(&ctx, &[lit("a", s("x"))], ["a", "b"]).unwrap();
    assert_eq!(got, [s("x"), s("")]);
    assert!(
        opt_strings(&ctx, &[lit("a", 1i64)], ["a"]).is_err(),
        "want type error"
    );
}

#[test]
fn test_parse_same_site() {
    for (st, want) in [
        ("", SameSite::Lax),
        ("Lax", SameSite::Lax),
        ("strict", SameSite::Strict),
        ("NONE", SameSite::None),
    ] {
        assert_eq!(parse_same_site(st).unwrap(), want, "{st:?}");
    }
    assert!(parse_same_site("loose").is_err());
}

#[test]
fn test_read_cookie() {
    let ctx = MapContext::new();
    let c = read_cookie(&ctx, &[lit("name", s("sid")), lit("value", s("v"))]).unwrap();
    let want = Cookie {
        name: s("sid"),
        value: s("v"),
        path: s("/"),
        secure: true,
        http_only: true,
        same_site: SameSite::Lax,
        ..Default::default()
    };
    assert_eq!(c, want, "defaults");
    let c = read_cookie(
        &ctx,
        &[
            lit("name", s("c")),
            lit("path", s("/api")),
            lit("domain", s("ex.com")),
            lit("max-age", 60i64),
            lit("secure", true),
            lit("http-only", false),
            lit("same-site", s("none")),
        ],
    )
    .unwrap();
    let want = Cookie {
        name: s("c"),
        path: s("/api"),
        domain: s("ex.com"),
        max_age: 60,
        secure: true,
        same_site: SameSite::None,
        ..Default::default()
    };
    assert_eq!(c, want, "set");
    let name = || lit("name", s("c"));
    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![lit("name", s(""))],
        vec![name(), lit("value", 1i64)],
        vec![name(), lit("max-age", s("1"))],
        vec![name(), lit("secure", s("yes"))],
        vec![name(), lit("http-only", s("yes"))],
        vec![name(), lit("same-site", s("x"))],
        vec![name(), lit("same-site", s("none")), lit("secure", false)],
    ];
    for (i, sp) in bad.iter().enumerate() {
        assert!(read_cookie(&ctx, sp).is_err(), "bad {i}: want error");
    }
}

#[test]
fn test_read_file_data() {
    let ctx = MapContext::new();
    ctx.set("data", Rc::new(s("PDF")));
    let good = [
        (
            "path",
            (
                vec![lit("path", s("/srv/docs/r.pdf"))],
                FileData {
                    path: s("/srv/docs/r.pdf"),
                    filename: s("r.pdf"),
                    content_type: s("application/pdf"),
                    disposition: s("attachment"),
                    ..Default::default()
                },
            ),
        ),
        (
            "content",
            (
                vec![
                    at("content", &["data"]),
                    lit("filename", s("x.unknownext")),
                    lit("disposition", s("inline")),
                ],
                FileData {
                    content: b"PDF".to_vec(),
                    filename: s("x.unknownext"),
                    content_type: s("application/octet-stream"),
                    disposition: s("inline"),
                    ..Default::default()
                },
            ),
        ),
        (
            "set",
            (
                vec![
                    lit("path", s("/a/b")),
                    lit("filename", s("c.bin")),
                    lit("content-type", s("text/csv")),
                ],
                FileData {
                    path: s("/a/b"),
                    filename: s("c.bin"),
                    content_type: s("text/csv"),
                    disposition: s("attachment"),
                    ..Default::default()
                },
            ),
        ),
    ];
    for (name, (specs, want)) in good {
        assert_eq!(read_file_data(&ctx, &specs).unwrap(), want, "{name}");
    }
    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![lit("path", s("/a")), lit("content", s("x"))],
        vec![lit("path", 1i64)],
        vec![lit("path", s("/srv/../etc/passwd"))],
        vec![lit("path", s("/a")), lit("disposition", s("download"))],
    ];
    for (i, sp) in bad.iter().enumerate() {
        assert!(read_file_data(&ctx, sp).is_err(), "bad {i}: want error");
    }
}

#[test]
fn test_redirect() {
    let ctx = MapContext::new();
    let loc = || lit("location", s("/home"));
    redirect(&ctx, &[loc()]).unwrap();
    let v = got(&ctx);
    assert!(v.kind == Kind::Redirect && v.status == 302 && v.location == "/home");
    redirect(&ctx, &[loc(), lit("status", 303i64)]).unwrap();
    assert_eq!(got(&ctx).status, 303);
    let bad: Vec<Vec<Rc<dyn Spec>>> = vec![
        vec![],
        vec![lit("location", s(""))],
        vec![loc(), lit("status", s("x"))],
        vec![loc(), lit("status", 200i64)],
    ];
    for (i, sp) in bad.iter().enumerate() {
        assert!(redirect(&ctx, sp).is_err(), "bad {i}: want error");
    }
}

#[test]
fn test_set_kind() {
    let ctx = MapContext::new();
    let mut body = AnyMap::new();
    body.insert(s("a"), Rc::new(1i64));
    ctx.set(
        CTX_KEY,
        Rc::new(Value {
            kind: Kind::Json,
            body: Some(body),
            headers: HashMap::from([(s("X"), vec![s("1")])]),
            cookies: vec![Cookie {
                name: s("c"),
                ..Default::default()
            }],
            ..Default::default()
        }),
    );
    set_kind(
        &ctx,
        Value {
            kind: Kind::NoContent,
            status: 204,
            ..Default::default()
        },
    );
    let v = got(&ctx);
    assert!(
        v.kind == Kind::NoContent
            && v.body.is_none()
            && v.headers["X"] == vec![s("1")]
            && v.cookies.len() == 1
    );
}
