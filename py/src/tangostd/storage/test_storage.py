import os
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import pytest
from botocore.exceptions import ClientError
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.storage import Funcs, delete_file, presign_url, upload_file
from tangostd.storage.is_not_found import _is_not_found
from tangostd.storage.new_s3_client import _new_s3_client


@pytest.fixture
def aws_env(monkeypatch, tmp_path):
    """Go isolateAWSEnv: 집의 AWS 설정·자격 증명을 쓰지 않게 가짜 값으로 막는다."""
    monkeypatch.setenv("AWS_CONFIG_FILE", str(tmp_path / "config"))
    monkeypatch.setenv("AWS_SHARED_CREDENTIALS_FILE", str(tmp_path / "credentials"))
    monkeypatch.setenv("AWS_ACCESS_KEY_ID", "AKIDTEST")
    monkeypatch.setenv("AWS_SECRET_ACCESS_KEY", "secret")
    monkeypatch.setenv("AWS_EC2_METADATA_DISABLED", "true")
    monkeypatch.setenv("AWS_MAX_ATTEMPTS", "1")
    for k in ["AWS_SESSION_TOKEN", "AWS_PROFILE", "AWS_DEFAULT_PROFILE", "AWS_REGION", "AWS_DEFAULT_REGION",
              "AWS_ENDPOINT_URL", "AWS_ENDPOINT_URL_S3"]:
        monkeypatch.delenv(k, raising=False)


class _Fake:
    """Go httptest.NewServer에 해당하는 로컬 가짜 S3 서버. 받은 요청을 적어 둔다."""

    def __init__(self, status_by_path):
        self.status_by_path = status_by_path
        self.method = self.path = self.ctype = ""
        self.body = b""
        fake = self

        class H(BaseHTTPRequestHandler):
            def _handle(self):
                n = int(self.headers.get("Content-Length") or 0)
                fake.method, fake.path = self.command, self.path.split("?")[0]
                fake.ctype, fake.body = self.headers.get("Content-Type", ""), self.rfile.read(n)
                code = fake.status_by_path.get(fake.path, fake.status_by_path.get("*", 200))
                self.send_response(code)
                self.send_header("Content-Length", "0")
                self.end_headers()

            do_PUT = do_DELETE = do_GET = _handle

            def log_message(self, *a):
                pass

        self.srv = ThreadingHTTPServer(("127.0.0.1", 0), H)
        self.url = f"http://127.0.0.1:{self.srv.server_port}"
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()

    def close(self):
        self.srv.shutdown()
        self.srv.server_close()


def i(n, v):
    return InSpec(n, value=v)


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_delete_file(aws_env, monkeypatch):
    fake = _Fake({"/bkt/gone": 404, "/bkt/denied": 403, "*": 204})
    try:
        ctx = MapContext()
        bucket, key, endpoint, region = i("bucket", "bkt"), i("key", "a.txt"), i("endpoint", fake.url), i("region", "us-east-1")
        delete_file(ctx, Specs([bucket, key, endpoint, region]))
        assert fake.method == "DELETE" and fake.path == "/bkt/a.txt"
        for missing in [[key, endpoint, region], [bucket, endpoint, region], [bucket, key, endpoint]]:
            with pytest.raises(Exception):
                delete_file(ctx, Specs(missing))
        with pytest.raises(TypeError):
            delete_file(ctx, Specs([bucket, key, i("endpoint", 1), region]))
        delete_file(ctx, Specs([bucket, i("key", "gone"), endpoint, region]))
        with pytest.raises(ClientError):
            delete_file(ctx, Specs([bucket, i("key", "denied"), endpoint, region]))
        monkeypatch.setenv("AWS_PROFILE", "no-such-profile")
        with pytest.raises(Exception):
            delete_file(ctx, Specs([bucket, key, endpoint, region]))
    finally:
        fake.close()


def _client_error(code, status):
    return ClientError({"Error": {"Code": code, "Message": "x"}, "ResponseMetadata": {"HTTPStatusCode": status}}, "Op")


def test_is_not_found():
    for e in [_client_error("NoSuchKey", 404), _client_error("NoSuchKey", 0), _client_error("404", 404),
              _client_error("", 404)]:
        assert _is_not_found(e)
    for e in [None, RuntimeError("other"), _client_error("AccessDenied", 403), _client_error("", 403)]:
        assert not _is_not_found(e)


def test_new_s3_client(aws_env, monkeypatch):
    c = _new_s3_client("", "ap-northeast-2")
    assert c.meta.region_name == "ap-northeast-2"
    assert c.meta.endpoint_url == "https://s3.ap-northeast-2.amazonaws.com"
    assert c.meta.config.s3 in (None, {})
    c = _new_s3_client("http://minio:9000", "us-east-1")
    assert c.meta.endpoint_url == "http://minio:9000" and c.meta.config.s3["addressing_style"] == "path"
    monkeypatch.setenv("AWS_PROFILE", "no-such-profile")
    with pytest.raises(Exception):
        _new_s3_client("", "us-east-1")


def test_presign_url(aws_env, monkeypatch):
    ctx = MapContext()
    bucket, key, region = i("bucket", "bkt"), i("key", "a.png"), i("region", "us-east-1")
    expires, endpoint = i("expires-in", 900), i("endpoint", "http://minio:9000")
    out = OutSpec("url", ["url"])
    presign_url(ctx, Specs([bucket, key, expires, endpoint, region, out]))
    v = ctx.get("url")
    assert v.startswith("http://minio:9000/bkt/a.png?") and "X-Amz-Expires=900" in v
    presign_url(ctx, Specs([bucket, key, region, out]))
    v = ctx.get("url")
    assert v.startswith("https://bkt.s3.amazonaws.com/a.png?") and "X-Amz-Expires=3600" in v
    for missing in [[key, region], [bucket, region], [bucket, key]]:
        with pytest.raises(Exception):
            presign_url(ctx, Specs(missing))
    with pytest.raises(TypeError):
        presign_url(ctx, Specs([bucket, key, i("expires-in", "900"), region]))
    with pytest.raises(TypeError):
        presign_url(ctx, Specs([bucket, key, i("endpoint", 1), region]))
    with pytest.raises(Exception):
        presign_url(ctx, Specs([bucket, key, i("region", "not a region!")]))
    with pytest.raises(ValueError):
        presign_url(ctx, Specs([bucket, key, region, OutSpec("url")]))
    monkeypatch.setenv("AWS_PROFILE", "no-such-profile")
    with pytest.raises(Exception):
        presign_url(ctx, Specs([bucket, key, region]))


def test_upload_file(aws_env, monkeypatch):
    fake = _Fake({"/bkt/denied": 403})
    try:
        ctx = MapContext()
        bucket, key, data = i("bucket", "bkt"), i("key", "a/b.png"), i("data", b"PNG")
        ctype, endpoint, region = i("content-type", "image/png"), i("endpoint", fake.url), i("region", "us-east-1")
        out = OutSpec("url", ["url"])
        upload_file(ctx, Specs([bucket, key, data, ctype, endpoint, region, out]))
        assert ctx.get("url") == fake.url + "/bkt/a/b.png"
        assert fake.path == "/bkt/a/b.png" and fake.ctype == "image/png" and b"PNG" in fake.body
        monkeypatch.setenv("AWS_ENDPOINT_URL_S3", fake.url)
        fake.path = ""
        upload_file(ctx, Specs([bucket, key, data, ctype, region, out]))
        assert ctx.get("url") == "https://bkt.s3.us-east-1.amazonaws.com/a/b.png"
        assert fake.path == "/bkt/a/b.png"  # 환경 변수 endpoint로 가짜 서버에 갔다
        monkeypatch.delenv("AWS_ENDPOINT_URL_S3")
        all_ = [bucket, key, data, ctype, endpoint, region]
        for n in range(len(all_)):
            if n == 4:
                continue
            with pytest.raises(Exception):
                upload_file(ctx, Specs(all_[:n] + all_[n + 1:]))
        with pytest.raises(TypeError):
            upload_file(ctx, Specs([bucket, key, data, ctype, i("endpoint", 1), region]))
        with pytest.raises(ClientError):
            upload_file(ctx, Specs([bucket, i("key", "denied"), data, ctype, endpoint, region]))
        with pytest.raises(ValueError):
            upload_file(ctx, Specs([bucket, key, data, ctype, endpoint, region, OutSpec("url")]))
        monkeypatch.setenv("AWS_PROFILE", "no-such-profile")
        with pytest.raises(Exception):
            upload_file(ctx, Specs(all_))
    finally:
        fake.close()
