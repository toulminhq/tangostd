use std::env;
use std::path::PathBuf;
use std::rc::Rc;
use std::sync::{Mutex, MutexGuard};

use s3::error::S3Error;
use toulmin::{MapContext, Spec};

use super::is_not_found::is_not_found;
use super::new_s3_client::new_s3_client;
use super::*;
use crate::file::fake_http_test::{resp, FakeHttp};
use crate::internal::testutil::{get, lit, out};

/// 프로세스 환경 변수를 바꾸는 시험을 차례로 돌린다(Go `t.Setenv`).
static ENV: Mutex<()> = Mutex::new(());

/// AWS 설정 환경 변수를 시험용으로 고정한다(Go `isolateAWSEnv`). 돌려받은 guard가 사는 동안
/// 다른 storage 시험은 기다린다. 자격 증명 파일은 없는 경로를 가리킨다.
fn isolate_aws_env() -> MutexGuard<'static, ()> {
    let g = ENV.lock().unwrap_or_else(|e| e.into_inner());
    let dir: PathBuf = env::temp_dir().join(format!("tangostd-storage-{}", std::process::id()));
    for (k, v) in [
        (
            "AWS_CONFIG_FILE",
            dir.join("config").to_string_lossy().into_owned(),
        ),
        (
            "AWS_SHARED_CREDENTIALS_FILE",
            dir.join("credentials").to_string_lossy().into_owned(),
        ),
        ("AWS_ACCESS_KEY_ID", "AKIDTEST".into()),
        ("AWS_SECRET_ACCESS_KEY", "secret".into()),
        ("AWS_SESSION_TOKEN", String::new()),
        ("AWS_EC2_METADATA_DISABLED", "true".into()),
        ("AWS_PROFILE", String::new()),
        ("AWS_REGION", String::new()),
        ("AWS_DEFAULT_REGION", String::new()),
        ("AWS_ENDPOINT_URL", String::new()),
        ("AWS_ENDPOINT_URL_S3", String::new()),
        ("AWS_MAX_ATTEMPTS", "1".into()),
    ] {
        env::set_var(k, v);
    }
    g
}

fn s(name: &str, v: &str) -> Rc<dyn Spec> {
    lit(name, v.to_string())
}

/// i번째를 뺀 specs.
fn without(all: &[Rc<dyn Spec>], i: usize) -> Vec<Rc<dyn Spec>> {
    let mut v = all.to_vec();
    v.remove(i);
    v
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/storage"))
        .unwrap();
}

#[test]
fn test_is_not_found() {
    for err in [
        S3Error::HttpFailWithBody(404, String::new()),
        S3Error::HttpFailWithBody(400, "<Error><Code>NoSuchKey</Code></Error>".into()),
    ] {
        assert!(is_not_found(&err), "want not-found: {err}");
    }
    for err in [
        S3Error::HttpFail,
        S3Error::HttpFailWithBody(403, "<Error><Code>AccessDenied</Code></Error>".into()),
        S3Error::HttpFailWithBody(403, String::new()),
    ] {
        assert!(!is_not_found(&err), "want not not-found: {err}");
    }
}

#[test]
fn test_new_s3_client() {
    let _g = isolate_aws_env();
    let c = new_s3_client("bkt", "", "ap-northeast-2").unwrap();
    assert_eq!(c.region().to_string(), "ap-northeast-2");
    assert!(!c.is_path_style());
    assert_eq!(c.url(), "https://bkt.s3.ap-northeast-2.amazonaws.com");
    let c = new_s3_client("bkt", "http://minio:9000", "us-east-1").unwrap();
    assert!(c.is_path_style());
    assert_eq!(c.url(), "http://minio:9000/bkt");
    env::set_var("AWS_PROFILE", "no-such-profile");
    assert!(
        new_s3_client("bkt", "", "us-east-1").is_err(),
        "missing profile"
    );
}

#[test]
fn test_delete_file() {
    let _g = isolate_aws_env();
    let srv = FakeHttp::start(|r| match r.path.as_str() {
        "/bkt/gone" => resp(404, &[], ""),
        "/bkt/denied" => resp(403, &[], ""),
        _ => resp(204, &[], ""),
    });
    let ctx = MapContext::new();
    let (bucket, key) = (s("bucket", "bkt"), s("key", "a.txt"));
    let (endpoint, region) = (s("endpoint", &srv.url), s("region", "us-east-1"));
    let all = vec![
        bucket.clone(),
        key.clone(),
        endpoint.clone(),
        region.clone(),
    ];
    delete_file(&ctx, &all).unwrap();
    let r = srv.seen().pop().unwrap();
    assert_eq!(
        (r.method.as_str(), r.path.as_str()),
        ("DELETE", "/bkt/a.txt")
    );
    for i in [0, 1, 3] {
        assert!(
            delete_file(&ctx, &without(&all, i)).is_err(),
            "missing input {i}"
        );
    }
    let bad_ep = lit("endpoint", 1i64);
    assert!(
        delete_file(&ctx, &[bucket.clone(), key.clone(), bad_ep, region.clone()]).is_err(),
        "mistyped endpoint"
    );
    delete_file(
        &ctx,
        &[
            bucket.clone(),
            s("key", "gone"),
            endpoint.clone(),
            region.clone(),
        ],
    )
    .expect("missing key must be success");
    assert!(
        delete_file(
            &ctx,
            &[
                bucket.clone(),
                s("key", "denied"),
                endpoint.clone(),
                region.clone()
            ]
        )
        .is_err(),
        "403"
    );
    env::set_var("AWS_PROFILE", "no-such-profile");
    assert!(delete_file(&ctx, &all).is_err(), "client setup");
}

#[test]
fn test_presign_url() {
    let _g = isolate_aws_env();
    let ctx = MapContext::new();
    let (bucket, key) = (s("bucket", "bkt"), s("key", "a.png"));
    let expires = lit("expires-in", 900i64);
    let endpoint = s("endpoint", "http://minio:9000");
    let region = s("region", "us-east-1");
    let o = out("url", &["url"]);
    presign_url(
        &ctx,
        &[
            bucket.clone(),
            key.clone(),
            expires,
            endpoint,
            region.clone(),
            o.clone(),
        ],
    )
    .unwrap();
    let url = get::<String>(&ctx, "url").unwrap();
    assert!(
        url.starts_with("http://minio:9000/bkt/a.png?") && url.contains("X-Amz-Expires=900"),
        "url {url}"
    );
    presign_url(&ctx, &[bucket.clone(), key.clone(), region.clone(), o]).unwrap();
    let url = get::<String>(&ctx, "url").unwrap();
    assert!(
        url.starts_with("https://bkt.s3.us-east-1.amazonaws.com/a.png?")
            && url.contains("X-Amz-Expires=3600"),
        "default url {url}"
    );
    let all = vec![bucket.clone(), key.clone(), region.clone()];
    for i in 0..3 {
        assert!(
            presign_url(&ctx, &without(&all, i)).is_err(),
            "missing input {i}"
        );
    }
    assert!(
        presign_url(
            &ctx,
            &[
                bucket.clone(),
                key.clone(),
                s("expires-in", "900"),
                region.clone()
            ]
        )
        .is_err(),
        "mistyped expires-in"
    );
    assert!(
        presign_url(
            &ctx,
            &[
                bucket.clone(),
                key.clone(),
                lit("endpoint", 1i64),
                region.clone()
            ]
        )
        .is_err(),
        "mistyped endpoint"
    );
    assert!(
        presign_url(
            &ctx,
            &[bucket.clone(), key.clone(), s("region", "not a region!")]
        )
        .is_err(),
        "invalid region"
    );
    assert!(
        presign_url(
            &ctx,
            &[bucket.clone(), key.clone(), region.clone(), out("url", &[])]
        )
        .is_err(),
        "bad out path"
    );
    env::set_var("AWS_PROFILE", "no-such-profile");
    assert!(presign_url(&ctx, &all).is_err(), "client setup");
}

#[test]
fn test_upload_file() {
    let _g = isolate_aws_env();
    let srv = FakeHttp::start(|r| {
        if r.path == "/bkt/denied" {
            resp(403, &[], "")
        } else {
            resp(200, &[], "")
        }
    });
    let ctx = MapContext::new();
    let (bucket, key) = (s("bucket", "bkt"), s("key", "a/b.png"));
    let data = lit("data", b"PNG".to_vec());
    let ctype = s("content-type", "image/png");
    let (endpoint, region) = (s("endpoint", &srv.url), s("region", "us-east-1"));
    let o = out("url", &["url"]);
    upload_file(
        &ctx,
        &[
            bucket.clone(),
            key.clone(),
            data.clone(),
            ctype.clone(),
            endpoint.clone(),
            region.clone(),
            o.clone(),
        ],
    )
    .unwrap();
    let r = srv.seen().pop().unwrap();
    assert_eq!(
        get::<String>(&ctx, "url").unwrap(),
        format!("{}/bkt/a/b.png", srv.url)
    );
    assert_eq!(r.path, "/bkt/a/b.png");
    assert_eq!(r.header("content-type"), Some("image/png"));
    assert!(String::from_utf8_lossy(&r.body).contains("PNG"));

    env::set_var("AWS_ENDPOINT_URL_S3", &srv.url);
    upload_file(
        &ctx,
        &[
            bucket.clone(),
            key.clone(),
            data.clone(),
            ctype.clone(),
            region.clone(),
            o,
        ],
    )
    .unwrap();
    assert_eq!(
        get::<String>(&ctx, "url").unwrap(),
        "https://bkt.s3.us-east-1.amazonaws.com/a/b.png"
    );
    assert_eq!(srv.seen().len(), 2, "env endpoint must receive the request");

    let all = vec![
        bucket.clone(),
        key.clone(),
        data.clone(),
        ctype.clone(),
        endpoint.clone(),
        region.clone(),
    ];
    for i in [0, 1, 2, 3, 5] {
        assert!(
            upload_file(&ctx, &without(&all, i)).is_err(),
            "missing input {i}"
        );
    }
    assert!(
        upload_file(
            &ctx,
            &[
                bucket.clone(),
                key.clone(),
                data.clone(),
                ctype.clone(),
                lit("endpoint", 1i64),
                region.clone()
            ]
        )
        .is_err(),
        "mistyped endpoint"
    );
    assert!(
        upload_file(
            &ctx,
            &[
                bucket.clone(),
                s("key", "denied"),
                data.clone(),
                ctype.clone(),
                endpoint.clone(),
                region.clone()
            ]
        )
        .is_err(),
        "403"
    );
    let mut bad_out = all.clone();
    bad_out.push(out("url", &[]));
    assert!(upload_file(&ctx, &bad_out).is_err(), "bad out path");
    env::set_var("AWS_PROFILE", "no-such-profile");
    assert!(upload_file(&ctx, &all).is_err(), "client setup");
}
