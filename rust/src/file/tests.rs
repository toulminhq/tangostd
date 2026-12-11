use std::any::Any;
use std::error::Error;
use std::fs;
use std::io::{self, Read};
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::{Arc, Mutex, MutexGuard};

use s3::creds::Credentials;
use s3::error::S3Error;
use s3::{Bucket, Region};
use toulmin::MapContext;

use super::default_model::DEFAULT_MODEL;
use super::fake_http_test::{resp, FakeHttp};
use super::is_not_found::is_not_found;
use super::local_file::LocalFile;
use super::open_local_root::open_local_root;
use super::require_model::require_model;
use super::s3_file::S3File;
use super::wrap_not_found::wrap_not_found;
use super::*;
use crate::errors::ServiceError;
use crate::internal::testutil::{get, lit, out};

/// 패키지 기본 모델을 건드리는 시험을 차례로 돌린다.
static GLOBAL: Mutex<()> = Mutex::new(());

fn lock() -> MutexGuard<'static, ()> {
    GLOBAL.lock().unwrap_or_else(|e| e.into_inner())
}

/// 시험마다 새로 만들고 drop할 때 지우는 임시 폴더(Go `t.TempDir`).
pub(crate) struct TempDir(PathBuf);

impl TempDir {
    pub(crate) fn new() -> Self {
        static N: AtomicUsize = AtomicUsize::new(0);
        let dir = std::env::temp_dir().join(format!(
            "tangostd-file-{}-{}",
            std::process::id(),
            N.fetch_add(1, Ordering::SeqCst)
        ));
        fs::create_dir_all(&dir).expect("temp dir");
        TempDir(dir)
    }

    pub(crate) fn path(&self) -> &Path {
        &self.0
    }

    fn s(&self) -> String {
        self.0.to_string_lossy().into_owned()
    }
}

impl Drop for TempDir {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

/// 가짜 서버를 가리키는 S3 버킷(Go `newTestS3Client`: path style, 익명).
fn new_test_bucket(url: &str) -> Box<Bucket> {
    Bucket::new(
        "bkt",
        Region::Custom {
            region: "us-east-1".into(),
            endpoint: url.into(),
        },
        Credentials::anonymous().unwrap(),
    )
    .unwrap()
    .with_path_style()
}

fn same(a: &Arc<dyn FileModel>, b: &Arc<dyn FileModel>) -> bool {
    std::ptr::addr_eq(Arc::as_ptr(a), Arc::as_ptr(b))
}

fn status(err: &(dyn Error + 'static)) -> Option<i64> {
    err.downcast_ref::<ServiceError>().map(|se| se.status)
}

fn read_all(mut r: Box<dyn Read>) -> String {
    let mut s = String::new();
    r.read_to_string(&mut s).unwrap();
    s
}

/// 항상 실패하는 reader(Go `iotest.ErrReader`).
struct ErrReader;

impl Read for ErrReader {
    fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
        Err(io::Error::other("file already closed"))
    }
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/file"))
        .unwrap();
}

#[test]
fn test_init() {
    let _g = lock();
    let dir = TempDir::new();
    let m = new_local_file(&dir.s());
    init(Some(m.clone()));
    let got = DEFAULT_MODEL.read().unwrap().clone().unwrap();
    assert!(same(&got, &m));
    init(None);
}

#[test]
fn test_require_model() {
    let _g = lock();
    init(None);
    assert!(require_model().is_err());
    let dir = TempDir::new();
    let m = new_local_file(&dir.s());
    init(Some(m.clone()));
    assert!(same(&require_model().unwrap(), &m));
    init(None);
}

#[test]
fn test_upload() {
    let _g = lock();
    let root = TempDir::new();
    init(Some(new_local_file(&root.s())));
    let ctx = MapContext::new();
    let key = lit("key", "a/b.txt".to_string());
    let body = lit("body", "hello".to_string());
    upload(&ctx, &[key.clone(), body.clone(), out("key", &["stored"])]).unwrap();
    assert_eq!(
        fs::read_to_string(root.path().join("a/b.txt")).unwrap(),
        "hello"
    );
    assert_eq!(get::<String>(&ctx, "stored").as_deref(), Some("a/b.txt"));
    assert!(
        upload(&ctx, std::slice::from_ref(&body)).is_err(),
        "missing key"
    );
    assert!(
        upload(&ctx, std::slice::from_ref(&key)).is_err(),
        "missing body"
    );
    assert!(
        upload(&ctx, &[key.clone(), body.clone(), out("key", &[])]).is_err(),
        "bad out path"
    );
    assert!(
        upload(&ctx, &[lit("key", "a/b.txt/c".to_string()), body.clone()]).is_err(),
        "storage failure"
    );
    init(None);
    assert!(upload(&ctx, &[key, body]).is_err(), "before init");
}

#[test]
fn test_download() {
    let _g = lock();
    let root = TempDir::new();
    fs::write(root.path().join("a.txt"), "hello").unwrap();
    init(Some(new_local_file(&root.s())));
    let ctx = MapContext::new();
    let key = lit("key", "a.txt".to_string());
    download(&ctx, &[key.clone(), out("body", &["content"])]).unwrap();
    assert_eq!(get::<String>(&ctx, "content").as_deref(), Some("hello"));
    assert!(download(&ctx, &[]).is_err(), "missing key");
    let missing = [lit("key", "missing.txt".to_string())];
    let err = download(&ctx, &missing).unwrap_err();
    assert_eq!(status(err.as_ref()), Some(404), "missing local file: {err}");
    assert!(
        download(&ctx, &[key.clone(), out("body", &[])]).is_err(),
        "bad out path"
    );

    let short = FakeHttp::start(|_| resp(200, &[("Content-Length", "100")], "abc"));
    init(Some(new_s3_file(new_test_bucket(&short.url))));
    let err = download(&ctx, std::slice::from_ref(&key)).unwrap_err();
    assert_eq!(status(err.as_ref()), None, "truncated body: {err}");

    let not_found = FakeHttp::start(|_| resp(404, &[], "404 page not found\n"));
    init(Some(new_s3_file(new_test_bucket(&not_found.url))));
    let err = download(&ctx, &missing).unwrap_err();
    assert_eq!(status(err.as_ref()), Some(404), "missing S3 object: {err}");

    init(None);
    assert!(download(&ctx, &[key]).is_err(), "before init");
}

#[test]
fn test_delete() {
    let _g = lock();
    let root = TempDir::new();
    let path = root.path().join("a.txt");
    fs::write(&path, "x").unwrap();
    init(Some(new_local_file(&root.s())));
    let ctx = MapContext::new();
    let key = [lit("key", "a.txt".to_string())];
    delete(&ctx, &key).unwrap();
    assert!(!path.exists(), "file still there");
    assert!(delete(&ctx, &[]).is_err(), "missing key");
    delete(&ctx, &key).expect("already missing file must be success");
    init(None);
    assert!(delete(&ctx, &key).is_err(), "before init");
}

#[test]
fn test_is_not_found() {
    let srv = FakeHttp::start(|r| {
        if r.path == "/bkt/gone" {
            resp(404, &[], "")
        } else {
            resp(403, &[], "")
        }
    });
    let f = new_s3_file(new_test_bucket(&srv.url));
    let s3_err = |key: &str| f.download(key).err().unwrap();
    let wrapped: Box<dyn Error> = Box::new(errors_wrap_io(io::ErrorKind::NotFound));
    let typed: Box<dyn Error> = Box::new(S3Error::HttpFailWithBody(404, String::new()));
    let coded: Box<dyn Error> = Box::new(S3Error::HttpFailWithBody(
        400,
        "<Error><Code>NoSuchKey</Code></Error>".into(),
    ));
    for err in [wrapped, typed, coded, s3_err("gone")] {
        assert!(is_not_found(err.as_ref()), "want not-found: {err}");
    }
    let other: Box<dyn Error> = "other".into();
    let denied_code: Box<dyn Error> = Box::new(S3Error::HttpFailWithBody(
        403,
        "<Error><Code>AccessDenied</Code></Error>".into(),
    ));
    for err in [other, denied_code, s3_err("denied")] {
        assert!(!is_not_found(err.as_ref()), "want not not-found: {err}");
    }
}

/// Go `fmt.Errorf("x: %w", fs.ErrNotExist)`: 원인 사슬 안의 NotFound.
fn errors_wrap_io(kind: io::ErrorKind) -> io::Error {
    io::Error::other(io::Error::from(kind))
}

#[test]
fn test_wrap_not_found() {
    let srv = FakeHttp::start(|r| match r.path.as_str() {
        "/bkt/nokey" => resp(
            404,
            &[("Content-Type", "application/xml")],
            "<Error><Code>NoSuchKey</Code><Message>gone</Message></Error>",
        ),
        "/bkt/gone" => resp(404, &[], ""),
        _ => resp(403, &[], ""),
    });
    let f = new_s3_file(new_test_bucket(&srv.url));
    let s3_err = |key: &str| f.download(key).err().unwrap();
    let no_such_key = s3_err("nokey");
    assert!(
        no_such_key.to_string().contains("NoSuchKey"),
        "S3 did not report NoSuchKey: {no_such_key}"
    );
    let cases: Vec<Box<dyn Error>> = vec![
        Box::new(errors_wrap_io(io::ErrorKind::NotFound)),
        no_such_key,
        Box::new(S3Error::HttpFailWithBody(404, String::new())),
        s3_err("gone"),
    ];
    for err in cases {
        let msg = err.to_string();
        let got = wrap_not_found(err);
        let se = got.downcast_ref::<ServiceError>().expect("ServiceError");
        assert_eq!((se.status, se.code.as_str()), (404, "not_found"));
        assert_eq!(got.source().map(|s| s.to_string()), Some(msg));
    }
    for err in [Box::<dyn Error>::from("boom"), s3_err("denied")] {
        let ptr = &*err as *const dyn Error as *const ();
        let got = wrap_not_found(err);
        assert_eq!(&*got as *const dyn Error as *const (), ptr, "unchanged");
    }
}

#[test]
fn test_new_local_file() {
    let f = new_local_file("/srv/up");
    let lf = (&*f as &dyn Any).downcast_ref::<LocalFile>().unwrap();
    assert_eq!(lf.root, "/srv/up");
}

#[test]
fn test_new_s3_file() {
    let f = new_s3_file(new_test_bucket("http://127.0.0.1:1"));
    let s = (&*f as &dyn Any).downcast_ref::<S3File>().unwrap();
    assert_eq!(s.bucket.name(), "bkt");
}

#[test]
fn test_open_local_root() {
    let dir = TempDir::new();
    let err = open_local_root(&dir.s(), "../x", false).unwrap_err();
    assert_eq!(
        status(err.as_ref()),
        Some(400),
        "key out of the root: {err}"
    );

    let blocker = dir.path().join("file");
    fs::write(&blocker, "x").unwrap();
    assert!(
        open_local_root(&blocker.join("root").to_string_lossy(), "a.txt", true).is_err(),
        "create_dir_all under a file"
    );

    let err = open_local_root(
        &dir.path().join("missing").to_string_lossy(),
        "a.txt",
        false,
    )
    .unwrap_err();
    assert!(is_not_found(err.as_ref()), "missing root: {err}");

    let created = dir.path().join("new");
    let (_, name) = open_local_root(&created.to_string_lossy(), "a/b.txt", true).unwrap();
    assert_eq!(name, PathBuf::from("a/b.txt"));
    assert!(created.is_dir(), "root not created");
}

#[test]
fn test_local_file_delete() {
    let root = TempDir::new();
    let path = root.path().join("a.txt");
    fs::write(&path, "x").unwrap();
    let f = new_local_file(&root.s());
    f.delete("a.txt").unwrap();
    assert!(!path.exists(), "file still there");
    f.delete("a.txt").expect("missing file must be success");
    fs::create_dir(root.path().join("dir")).unwrap();
    fs::write(root.path().join("dir/b"), "x").unwrap();
    assert!(f.delete("dir").is_err(), "non-empty directory");
}

#[test]
fn test_local_file_download() {
    let root = TempDir::new();
    fs::write(root.path().join("a.txt"), "hello").unwrap();
    let f = new_local_file(&root.s());
    assert_eq!(read_all(f.download("a.txt").unwrap()), "hello");
    assert!(f.download("missing.txt").is_err(), "missing file");
    assert!(f.download("../a.txt").is_err(), "key out of the root");
}

#[test]
fn test_local_file_escape() {
    let base = TempDir::new();
    let root = base.path().join("root");
    let outside = base.path().join("secret.txt");
    fs::write(&outside, "secret").unwrap();
    let f = new_local_file(&root.to_string_lossy());
    let is400 = |err: Box<dyn Error>| status(err.as_ref()) == Some(400);
    let outside_s = outside.to_string_lossy().into_owned();
    for key in [
        "../secret.txt",
        "a/../../secret.txt",
        outside_s.as_str(),
        "",
    ] {
        assert!(
            is400(f.upload(key, &mut "pwned".as_bytes()).unwrap_err()),
            "upload({key:?})"
        );
        assert!(is400(f.download(key).err().unwrap()), "download({key:?})");
        assert!(is400(f.delete(key).unwrap_err()), "delete({key:?})");
    }
    assert_eq!(fs::read_to_string(&outside).unwrap(), "secret");
    f.upload("in/a.txt", &mut "ok".as_bytes()).unwrap();
    std::os::unix::fs::symlink(base.path(), root.join("link")).unwrap();
    assert!(
        f.download("link/secret.txt").is_err(),
        "symlink out of the root"
    );
    assert!(
        f.delete("link/secret.txt").is_err(),
        "delete through symlink out of the root"
    );
    assert!(
        f.upload("link/secret.txt", &mut "pwned".as_bytes())
            .is_err(),
        "upload through symlink out of the root"
    );
    assert_eq!(fs::read_to_string(&outside).unwrap(), "secret");
    f.download("in/a.txt").unwrap();
}

#[test]
fn test_local_file_root() {
    let base = TempDir::new();
    let f = new_local_file(&base.path().join("missing").to_string_lossy());
    let err = f.download("a.txt").err().unwrap();
    assert!(
        is_not_found(err.as_ref()),
        "download under a missing root: {err}"
    );
    f.delete("a.txt").expect("delete under a missing root");
    f.upload("a.txt", &mut "x".as_bytes())
        .expect("upload creates the root");
    let file = base.path().join("file");
    fs::write(&file, "").unwrap();
    assert!(
        new_local_file(&file.join("root").to_string_lossy())
            .upload("a.txt", &mut "x".as_bytes())
            .is_err(),
        "root under a file"
    );
    assert!(
        new_local_file(&file.to_string_lossy())
            .upload("a.txt", &mut "x".as_bytes())
            .is_err(),
        "root is a file"
    );
}

#[test]
fn test_local_file_upload() {
    let root = TempDir::new();
    let f = new_local_file(&root.s());
    f.upload("a/b/c.txt", &mut "nested".as_bytes()).unwrap();
    assert_eq!(
        fs::read_to_string(root.path().join("a/b/c.txt")).unwrap(),
        "nested"
    );
    assert!(
        f.upload("a/b/c.txt/d.txt", &mut "x".as_bytes()).is_err(),
        "create_dir_all under a file"
    );
    assert!(
        f.upload("a/b", &mut "x".as_bytes()).is_err(),
        "create over a directory"
    );
    assert!(
        f.upload("../e.txt", &mut "x".as_bytes()).is_err(),
        "key out of the root"
    );
    assert!(
        f.upload("e.txt", &mut ErrReader).is_err(),
        "copy from failing reader"
    );
}

#[test]
fn test_s3_file_delete() {
    let srv = FakeHttp::start(|r| match r.path.as_str() {
        "/bkt/gone.txt" => resp(404, &[], ""),
        "/bkt/nosuchkey.txt" => resp(
            400,
            &[("Content-Type", "application/xml")],
            "<Error><Code>NoSuchKey</Code><Message>m</Message></Error>",
        ),
        "/bkt/a.txt" if r.method == "DELETE" => resp(204, &[], ""),
        _ => resp(403, &[], ""),
    });
    let f = new_s3_file(new_test_bucket(&srv.url));
    f.delete("a.txt").unwrap();
    for missing in ["gone.txt", "nosuchkey.txt"] {
        f.delete(missing)
            .unwrap_or_else(|e| panic!("{missing}: missing key must be success: {e}"));
    }
    assert!(f.delete("other.txt").is_err(), "403");
}

#[test]
fn test_s3_file_download() {
    let srv = FakeHttp::start(|r| {
        if r.method == "GET" && r.path == "/bkt/a.txt" {
            resp(200, &[], "hello")
        } else {
            resp(404, &[], "")
        }
    });
    let f = new_s3_file(new_test_bucket(&srv.url));
    assert_eq!(read_all(f.download("a.txt").unwrap()), "hello");
    assert!(f.download("missing.txt").is_err(), "404");
}

#[test]
fn test_s3_file_upload() {
    let srv = FakeHttp::start(|_| resp(200, &[], ""));
    let f = new_s3_file(new_test_bucket(&srv.url));
    f.upload("a/b.txt", &mut "hello".as_bytes()).unwrap();
    let seen = srv.seen();
    let r = seen.last().unwrap();
    assert_eq!(
        (r.method.as_str(), r.path.as_str()),
        ("PUT", "/bkt/a/b.txt")
    );
    assert!(String::from_utf8_lossy(&r.body).contains("hello"));
    let bad = FakeHttp::start(|_| resp(403, &[], ""));
    assert!(
        new_s3_file(new_test_bucket(&bad.url))
            .upload("k", &mut "x".as_bytes())
            .is_err(),
        "403"
    );
}
