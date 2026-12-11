import errno
import io
import os
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import boto3
import pytest
from botocore import UNSIGNED
from botocore.config import Config
from botocore.exceptions import ClientError
from toulmin import InSpec, MapContext, OutSpec, Specs

import tangostd.file.default_model as dm
from tangostd.errors import ServiceError
from tangostd.file import Funcs, delete, download, init, new_local_file, new_s3_file, upload
from tangostd.file.is_not_found import _is_not_found
from tangostd.file.local_file import _LocalFile
from tangostd.file.open_local_root import _open_local_root
from tangostd.file.require_model import _require_model
from tangostd.file.s3_file import _S3File
from tangostd.file.wrap_not_found import _wrap_not_found


class _Fake:
    """Go httptest.NewServer에 해당하는 로컬 가짜 서버. handler(method, path, body)는
    (status, headers, body)를 돌려준다."""

    def __init__(self, handler):
        fake = self

        class H(BaseHTTPRequestHandler):
            def _handle(self):
                n = int(self.headers.get("Content-Length") or 0)
                status, headers, body = handler(self.command, self.path.split("?")[0], self.rfile.read(n))
                self.send_response(status)
                headers = {"Content-Length": str(len(body)), **headers}
                for k, v in headers.items():
                    self.send_header(k, v)
                self.end_headers()
                if self.command != "HEAD":
                    self.wfile.write(body)

            do_PUT = do_DELETE = do_GET = do_HEAD = _handle

            def log_message(self, *a):
                pass

        self.srv = ThreadingHTTPServer(("127.0.0.1", 0), H)
        self.url = f"http://127.0.0.1:{self.srv.server_port}"
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()
        _ = fake

    def close(self):
        self.srv.shutdown()
        self.srv.server_close()


@pytest.fixture
def fake_server():
    made = []

    def make(handler):
        f = _Fake(handler)
        made.append(f)
        return f

    yield make
    for f in made:
        f.close()


def _new_test_s3_client(url):
    # Go newTestS3Client: 익명 자격, 경로 방식, 재시도 없음.
    return boto3.session.Session().client(
        "s3", region_name="us-east-1", endpoint_url=url,
        config=Config(signature_version=UNSIGNED, s3={"addressing_style": "path"},
                      retries={"max_attempts": 1, "mode": "standard"}))


NO_SUCH_KEY = b"<Error><Code>NoSuchKey</Code><Message>gone</Message></Error>"


def i(n, v):
    return InSpec(n, value=v)


@pytest.fixture(autouse=True)
def reset_model():
    yield
    init(None)


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_init(tmp_path):
    m = new_local_file(str(tmp_path))
    init(m)
    assert dm._default_model is m


def test_delete(tmp_path):
    path = tmp_path / "a.txt"
    path.write_bytes(b"x")
    init(new_local_file(str(tmp_path)))
    ctx = MapContext()
    key = Specs([i("key", "a.txt")])
    delete(ctx, key)
    assert not path.exists()
    with pytest.raises(ValueError):
        delete(ctx, Specs())
    delete(ctx, key)
    init(None)
    with pytest.raises(RuntimeError):
        delete(ctx, key)


def test_download(tmp_path, fake_server):
    (tmp_path / "a.txt").write_bytes(b"hello")
    init(new_local_file(str(tmp_path)))
    ctx = MapContext()
    key = i("key", "a.txt")
    download(ctx, Specs([key, OutSpec("body", ["content"])]))
    assert ctx.get("content") == "hello"
    with pytest.raises(ValueError):
        download(ctx, Specs())
    missing = Specs([i("key", "missing.txt")])
    with pytest.raises(ServiceError) as ei:
        download(ctx, missing)
    assert ei.value.status == 404
    with pytest.raises(ValueError):
        download(ctx, Specs([key, OutSpec("body")]))

    short = fake_server(lambda m, p, b: (200, {"Content-Length": "100"}, b"abc"))
    init(new_s3_file(_new_test_s3_client(short.url), "bkt"))
    with pytest.raises(Exception) as ei:
        download(ctx, Specs([key]))
    assert not isinstance(ei.value, ServiceError)
    not_found = fake_server(lambda m, p, b: (404, {}, b"404 page not found\n"))
    init(new_s3_file(_new_test_s3_client(not_found.url), "bkt"))
    with pytest.raises(ServiceError) as ei:
        download(ctx, missing)
    assert ei.value.status == 404
    init(None)
    with pytest.raises(RuntimeError):
        download(ctx, Specs([key]))


def test_download_keeps_bytes(tmp_path):
    (tmp_path / "b.bin").write_bytes(b"\xff\x00a")
    init(new_local_file(str(tmp_path)))
    ctx = MapContext()
    download(ctx, Specs([i("key", "b.bin"), OutSpec("body", ["content"])]))
    upload(ctx, Specs([i("key", "c.bin"), InSpec("body", ["content"])]))
    assert (tmp_path / "c.bin").read_bytes() == b"\xff\x00a"


def _s3_err(f, key):
    try:
        f.download(key)
    except Exception as e:
        return e
    raise AssertionError("want error")


def test_is_not_found(fake_server):
    srv = fake_server(lambda m, p, b: (404, {}, b"") if p == "/bkt/gone" else (403, {}, b""))
    f = new_s3_file(_new_test_s3_client(srv.url), "bkt")
    chained = RuntimeError("x")
    chained.__cause__ = FileNotFoundError(errno.ENOENT, "nope")
    nsk = ClientError({"Error": {"Code": "NoSuchKey"}}, "GetObject")
    for e in [chained, FileNotFoundError(), nsk, _s3_err(f, "gone")]:
        assert _is_not_found(e), e
    denied = ClientError({"Error": {"Code": "AccessDenied"}, "ResponseMetadata": {"HTTPStatusCode": 403}}, "X")
    for e in [None, RuntimeError("other"), denied, _s3_err(f, "denied")]:
        assert not _is_not_found(e), e


def test_local_file_delete(tmp_path):
    path = tmp_path / "a.txt"
    path.write_bytes(b"x")
    f = new_local_file(str(tmp_path))
    f.delete("a.txt")
    assert not path.exists()
    f.delete("a.txt")
    (tmp_path / "dir").mkdir()
    (tmp_path / "dir" / "b").write_bytes(b"x")
    with pytest.raises(OSError):
        f.delete("dir")


def test_local_file_download(tmp_path):
    (tmp_path / "a.txt").write_bytes(b"hello")
    f = new_local_file(str(tmp_path))
    with f.download("a.txt") as rc:
        assert rc.read() == b"hello"
    with pytest.raises(FileNotFoundError):
        f.download("missing.txt")
    with pytest.raises(ServiceError):
        f.download("../a.txt")


def test_local_file_escape(tmp_path):
    base = tmp_path
    root = base / "root"
    outside = base / "secret.txt"
    outside.write_bytes(b"secret")
    f = new_local_file(str(root))
    for key in ["../secret.txt", "a/../../secret.txt", str(outside), ""]:
        for op in [lambda k: f.upload(k, io.BytesIO(b"pwned")), f.download, f.delete]:
            with pytest.raises(ServiceError) as ei:
                op(key)
            assert ei.value.status == 400
    assert outside.read_bytes() == b"secret"
    f.upload("in/a.txt", io.BytesIO(b"ok"))
    os.symlink(base, root / "link")
    with pytest.raises(OSError):
        f.download("link/secret.txt")
    with pytest.raises(OSError):
        f.delete("link/secret.txt")
    with pytest.raises(OSError):
        f.upload("link/secret.txt", io.BytesIO(b"pwned"))
    assert outside.read_bytes() == b"secret"
    f.download("in/a.txt").close()


def test_local_file_root(tmp_path):
    f = new_local_file(str(tmp_path / "missing"))
    with pytest.raises(FileNotFoundError):
        f.download("a.txt")
    f.delete("a.txt")
    f.upload("a.txt", io.BytesIO(b"x"))
    file = tmp_path / "file"
    file.write_bytes(b"")
    with pytest.raises(OSError):
        new_local_file(str(file / "root")).upload("a.txt", io.BytesIO(b"x"))
    with pytest.raises(OSError):
        new_local_file(str(file)).upload("a.txt", io.BytesIO(b"x"))


class _ErrReader(io.RawIOBase):
    def readinto(self, b):
        raise OSError("file already closed")


def test_local_file_upload(tmp_path):
    f = new_local_file(str(tmp_path))
    f.upload("a/b/c.txt", io.BytesIO(b"nested"))
    assert (tmp_path / "a/b/c.txt").read_bytes() == b"nested"
    with pytest.raises(OSError):
        f.upload("a/b/c.txt/d.txt", io.BytesIO(b"x"))
    with pytest.raises(OSError):
        f.upload("a/b", io.BytesIO(b"x"))
    with pytest.raises(ServiceError):
        f.upload("../e.txt", io.BytesIO(b"x"))
    with pytest.raises(OSError):
        f.upload("e.txt", _ErrReader())


def test_new_local_file():
    f = new_local_file("/srv/up")
    assert isinstance(f, _LocalFile) and f.root == "/srv/up"


def test_new_s3_file():
    c = _new_test_s3_client("http://127.0.0.1:1")
    f = new_s3_file(c, "bkt")
    assert isinstance(f, _S3File) and f.client is c and f.bucket == "bkt"


def test_open_local_root(tmp_path):
    with pytest.raises(ServiceError) as ei:
        _open_local_root(str(tmp_path), "../x", False)
    assert ei.value.status == 400
    blocker = tmp_path / "file"
    blocker.write_bytes(b"x")
    with pytest.raises(OSError):
        _open_local_root(str(blocker / "root"), "a.txt", True)
    with pytest.raises(FileNotFoundError):
        _open_local_root(str(tmp_path / "missing"), "a.txt", False)
    created = tmp_path / "new"
    name = _open_local_root(str(created), "a/b.txt", True)
    assert name == os.path.join(str(created), "a", "b.txt")
    assert created.is_dir()


def test_require_model(tmp_path):
    init(None)
    with pytest.raises(RuntimeError):
        _require_model()
    m = new_local_file(str(tmp_path))
    init(m)
    assert _require_model() is m


def test_s3_file_delete(fake_server):
    def h(method, path, body):
        if path == "/bkt/gone.txt":
            return 404, {}, b""
        if path == "/bkt/nosuchkey.txt":
            return 400, {"Content-Type": "application/xml"}, b"<Error><Code>NoSuchKey</Code><Message>m</Message></Error>"
        if method != "DELETE" or path != "/bkt/a.txt":
            return 403, {}, b""
        return 204, {}, b""

    srv = fake_server(h)
    f = new_s3_file(_new_test_s3_client(srv.url), "bkt")
    f.delete("a.txt")
    for missing in ["gone.txt", "nosuchkey.txt"]:
        f.delete(missing)
    with pytest.raises(ClientError):
        f.delete("other.txt")


def test_s3_file_download(fake_server):
    srv = fake_server(lambda m, p, b: (200, {}, b"hello") if (m, p) == ("GET", "/bkt/a.txt") else (404, {}, b""))
    f = new_s3_file(_new_test_s3_client(srv.url), "bkt")
    rc = f.download("a.txt")
    assert rc.read() == b"hello"
    rc.close()
    with pytest.raises(ClientError):
        f.download("missing.txt")


def test_s3_file_upload(fake_server):
    got = {}

    def h(method, path, body):
        got.update(method=method, path=path, body=body)
        return 200, {}, b""

    srv = fake_server(h)
    new_s3_file(_new_test_s3_client(srv.url), "bkt").upload("a/b.txt", io.BytesIO(b"hello"))
    assert got["method"] == "PUT" and got["path"] == "/bkt/a/b.txt" and b"hello" in got["body"]
    bad = fake_server(lambda m, p, b: (403, {}, b""))
    with pytest.raises(ClientError):
        new_s3_file(_new_test_s3_client(bad.url), "bkt").upload("k", io.BytesIO(b"x"))


def test_upload(tmp_path):
    init(new_local_file(str(tmp_path)))
    ctx = MapContext()
    key, body = i("key", "a/b.txt"), i("body", "hello")
    upload(ctx, Specs([key, body, OutSpec("key", ["stored"])]))
    assert (tmp_path / "a/b.txt").read_bytes() == b"hello"
    assert ctx.get("stored") == "a/b.txt"
    for s in [Specs([body]), Specs([key])]:
        with pytest.raises(ValueError):
            upload(ctx, s)
    with pytest.raises(ValueError):
        upload(ctx, Specs([key, body, OutSpec("key")]))
    with pytest.raises(OSError):
        upload(ctx, Specs([i("key", "a/b.txt/c"), body]))
    init(None)
    with pytest.raises(RuntimeError):
        upload(ctx, Specs([key, body]))


def test_wrap_not_found(fake_server):
    def h(method, path, body):
        if path == "/bkt/nokey":
            return 404, {"Content-Type": "application/xml"}, NO_SUCH_KEY
        if path == "/bkt/gone":
            return 404, {}, b""
        return 403, {}, b""

    srv = fake_server(h)
    client = _new_test_s3_client(srv.url)
    f = new_s3_file(client, "bkt")
    no_such_key = _s3_err(f, "nokey")
    assert isinstance(no_such_key, client.exceptions.NoSuchKey)
    for e in [FileNotFoundError(errno.ENOENT, "open"), no_such_key, _s3_err(f, "gone")]:
        got = _wrap_not_found(e)
        assert isinstance(got, ServiceError) and got.status == 404 and got.code == "not_found" and got.unwrap() is e
    for e in [RuntimeError("boom"), _s3_err(f, "denied")]:
        assert _wrap_not_found(e) is e
