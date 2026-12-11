import os

import pytest
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.response import (
    CTX_KEY, FileData, Funcs, Kind, Value, clear_cookie, cookie, file, from_ctx, header, json,
    json_status, no_content, redirect,
)
from tangostd.response.add_cookie import _add_cookie
from tangostd.response.content_type_of import _content_type_of
from tangostd.response.has_dot_dot import _has_dot_dot
from tangostd.response.is_redirect_status import _is_redirect_status
from tangostd.response.opt_bool import _opt_bool
from tangostd.response.opt_strings import _opt_strings
from tangostd.response.parse_same_site import _parse_same_site
from tangostd.response.read_cookie import _new_cookie, _read_cookie
from tangostd.response.read_file_data import _read_file_data
from tangostd.response.set_kind import _set_kind


def i(n, v):
    return InSpec(n, value=v)


def S(*xs):
    return Specs(list(xs))


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_add_cookie():
    ctx = MapContext()
    _add_cookie(ctx, _new_cookie("a", "", "/", "", 0, True, True, "Lax"))
    before, _ = from_ctx(ctx)
    _add_cookie(ctx, _new_cookie("b", "", "/", "", 0, True, True, "Lax"))
    got, _ = from_ctx(ctx)
    assert len(before.cookies) == 1 and len(got.cookies) == 2 and got.cookies[1].key == "b"


def test_clear_cookie():
    ctx = MapContext()
    clear_cookie(ctx, S(i("name", "sid")))
    clear_cookie(ctx, S(i("name", "r"), i("path", "/auth"), i("domain", "ex.com")))
    got, _ = from_ctx(ctx)
    want = [_new_cookie("sid", "", "/", "", -1, True, True, "Lax"),
            _new_cookie("r", "", "/auth", "ex.com", -1, True, True, "Lax")]
    assert got.cookies == want and got.kind == ""
    assert got.cookies[0]["max-age"] == "0"
    for s in [S(), S(i("name", "")), S(i("name", "a"), i("path", 1))]:
        with pytest.raises(Exception):
            clear_cookie(ctx, s)


def test_content_type_of():
    assert _content_type_of("a.json").startswith("application/json")
    assert _content_type_of("noext") == "application/octet-stream"


def test_cookie():
    ctx = MapContext()
    no_content(ctx, S())
    for n in ["a", "b"]:
        cookie(ctx, S(i("name", n)))
    got, _ = from_ctx(ctx)
    assert got.kind == Kind.NO_CONTENT and len(got.cookies) == 2 and got.cookies[1].key == "b"
    with pytest.raises(Exception):
        cookie(ctx, S())


def test_file():
    ctx = MapContext()
    file(ctx, S(i("content", "hi"), i("filename", "a.txt")))
    got, _ = from_ctx(ctx)
    assert got.kind == Kind.FILE and got.status == 0 and got.file.content == b"hi" and got.file.disposition == "attachment"
    with pytest.raises(Exception):
        file(ctx, S())


def test_from():
    ctx = MapContext()
    assert from_ctx(ctx)[1] is False
    ctx.set("response", {})
    assert from_ctx(ctx)[1] is False
    ctx.set("response", Value(kind=Kind.JSON))
    v, ok = from_ctx(ctx)
    assert ok and v.kind == Kind.JSON
    assert CTX_KEY == "response"


@pytest.mark.parametrize("path,bad", [
    ("uploads/../../etc/passwd", True), ("../secret", True), ("uploads\\..\\secret", True), ("/abs/..", True),
    ("uploads/a..b.txt", False), ("uploads/report.pdf", False), ("/var/data/x.csv", False),
])
def test_has_dot_dot(path, bad):
    assert _has_dot_dot(path) is bad
    if bad:
        with pytest.raises(ValueError):
            file(MapContext(), S(i("path", path)))
    else:
        file(MapContext(), S(i("path", path)))


def test_header():
    ctx = MapContext()

    def h(n, v):
        return S(i("name", n), i("value", v))

    header(ctx, h("x-a", "1"))
    before, _ = from_ctx(ctx)
    redirect(ctx, S(i("location", "/")))
    header(ctx, h("X-A", "2"))
    got, _ = from_ctx(ctx)
    assert got.kind == Kind.REDIRECT and got.headers["X-A"] == ["1", "2"] and len(before.headers["X-A"]) == 1
    for s in [S(), h("", "v"), S(i("name", "n"))]:
        with pytest.raises(Exception):
            header(ctx, s)


def test_is_redirect_status():
    for s, want in {301: True, 302: True, 303: True, 307: True, 308: True, 300: False, 304: False, 200: False}.items():
        assert _is_redirect_status(s) is want


def test_json_status():
    ctx = MapContext()
    body = {"job": "j1"}
    json_status(ctx, S(i("status", 202), i("body", body)))
    got, _ = from_ctx(ctx)
    assert got.kind == Kind.JSON and got.status == 202 and got.body == body
    json_status(ctx, S(i("status", 201)))
    got, _ = from_ctx(ctx)
    assert got.status == 201 and got.body == {}
    for s in [S(), S(i("status", 99)), S(i("status", 600)), S(i("status", 200), i("body", "x"))]:
        with pytest.raises(Exception):
            json_status(ctx, s)


def test_json():
    ctx = MapContext()
    ctx.set("user", {"id": 7, "email": "a@b.c"})
    header(ctx, S(i("name", "X-A"), i("value", "1")))
    specs = S(InSpec("user", ["user"]), InSpec("id", ["user", "id"]), i("access_token", "tok"), i("total", 3),
              InSpec("missing", ["nope"]), OutSpec("x", ["x"]))
    json(ctx, specs)
    got, _ = from_ctx(ctx)
    want = {"user": {"id": 7, "email": "a@b.c"}, "id": 7, "access_token": "tok", "total": 3, "missing": None}
    assert got.kind == Kind.JSON and got.status == 0 and got.body == want and got.headers["X-A"] == ["1"]
    assert ctx.get("x", "absent") == "absent"
    json(ctx, S())
    assert from_ctx(ctx)[0].body == {}


def test_no_content():
    ctx = MapContext()
    cookie(ctx, S(i("name", "a")))
    json(ctx, S(i("x", "1")))
    no_content(ctx, S())
    got, _ = from_ctx(ctx)
    assert got.kind == Kind.NO_CONTENT and got.status == 204 and got.body is None and len(got.cookies) == 1


def test_opt_bool():
    ctx = MapContext()
    assert _opt_bool(ctx, S(), "s", True) is True
    assert _opt_bool(ctx, S(i("s", False)), "s", True) is False
    with pytest.raises(TypeError):
        _opt_bool(ctx, S(i("s", "no")), "s", True)


def test_opt_strings():
    ctx = MapContext()
    assert _opt_strings(ctx, S(i("a", "x")), "a", "b") == {"a": "x", "b": ""}
    with pytest.raises(TypeError):
        _opt_strings(ctx, S(i("a", 1)), "a")


def test_parse_same_site():
    for s, want in {"": "Lax", "Lax": "Lax", "strict": "Strict", "NONE": "None"}.items():
        assert _parse_same_site(s) == want
    with pytest.raises(ValueError):
        _parse_same_site("loose")


def test_read_cookie():
    ctx = MapContext()
    got = _read_cookie(ctx, S(i("name", "sid"), i("value", "v")))
    assert got == _new_cookie("sid", "v", "/", "", 0, True, True, "Lax")
    assert "Max-Age" not in got.OutputString()
    got = _read_cookie(ctx, S(i("name", "c"), i("path", "/api"), i("domain", "ex.com"), i("max-age", 60),
                               i("secure", True), i("http-only", False), i("same-site", "none")))
    assert got == _new_cookie("c", "", "/api", "ex.com", 60, True, False, "None")
    assert got["max-age"] == "60" and got["httponly"] is False
    name = i("name", "c")
    bad = [S(), S(i("name", "")), S(name, i("value", 1)), S(name, i("max-age", "1")), S(name, i("secure", "yes")),
           S(name, i("http-only", "yes")), S(name, i("same-site", "x")),
           S(name, i("same-site", "none"), i("secure", False))]
    for s in bad:
        with pytest.raises(Exception):
            _read_cookie(ctx, s)


def test_read_file_data():
    ctx = MapContext()
    ctx.set("data", "PDF")
    good = {
        "path": (S(i("path", "/srv/docs/r.pdf")),
                 FileData(path="/srv/docs/r.pdf", filename="r.pdf", content_type="application/pdf", disposition="attachment")),
        "content": (S(InSpec("content", ["data"]), i("filename", "x.unknownext"), i("disposition", "inline")),
                    FileData(content=b"PDF", filename="x.unknownext", content_type="application/octet-stream", disposition="inline")),
        "set": (S(i("path", "/a/b"), i("filename", "c.bin"), i("content-type", "text/csv")),
                FileData(path="/a/b", filename="c.bin", content_type="text/csv", disposition="attachment")),
    }
    for name, (specs, want) in good.items():
        assert _read_file_data(ctx, specs) == want, name
    bad = [S(), S(i("path", "/a"), i("content", "x")), S(i("path", 1)), S(i("path", "/srv/../etc/passwd")),
           S(i("path", "/a"), i("disposition", "download"))]
    for s in bad:
        with pytest.raises(Exception):
            _read_file_data(ctx, s)


def test_redirect():
    ctx = MapContext()
    loc = i("location", "/home")
    redirect(ctx, S(loc))
    got, _ = from_ctx(ctx)
    assert got.kind == Kind.REDIRECT and got.status == 302 and got.location == "/home"
    redirect(ctx, S(loc, i("status", 303)))
    assert from_ctx(ctx)[0].status == 303
    for s in [S(), S(i("location", "")), S(loc, i("status", "x")), S(loc, i("status", 200))]:
        with pytest.raises(Exception):
            redirect(ctx, s)


def test_set_kind():
    ctx = MapContext()
    ctx.set("response", Value(kind=Kind.JSON, body={"a": 1}, headers={"X": ["1"]},
                              cookies=[_new_cookie("c", "", "/", "", 0, True, True, "Lax")]))
    _set_kind(ctx, Value(kind=Kind.NO_CONTENT, status=204))
    got, _ = from_ctx(ctx)
    assert got.kind == Kind.NO_CONTENT and got.body is None and got.headers["X"] == ["1"] and len(got.cookies) == 1
