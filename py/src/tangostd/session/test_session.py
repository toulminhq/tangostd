import os
import time

import pytest
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.session import Funcs, delete, get, init, new_memory_session, set
from tangostd.session import default_model
from tangostd.session.require_model import _require_model
from tangostd.errors import ServiceError


class ErrModel:
    """get이 실패하는 모델: do get의 모델 실패 분기를 시험한다."""

    def get(self, key):
        raise RuntimeError("session down")


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_init():
    m = new_memory_session()
    init(m)
    assert default_model._default_model is m


def test_require_model():
    init(None)
    with pytest.raises(RuntimeError):
        _require_model()
    m = new_memory_session()
    init(m)
    assert _require_model() is m


def test_set():
    init(new_memory_session())
    ctx = MapContext()
    key, value, ttl = InSpec("key", value="k"), InSpec("value", value="v"), InSpec("ttl", value=60)
    set(ctx, Specs([key, value, ttl]))
    assert default_model._default_model.get("k") == (True, "v")
    for specs in [Specs([value, ttl]), Specs([key, ttl]), Specs([key, value])]:
        with pytest.raises(ValueError):
            set(ctx, specs)
    init(None)
    with pytest.raises(RuntimeError):
        set(ctx, Specs([key, value, ttl]))


def test_get():
    m = new_memory_session()
    init(m)
    m.set("live", "v", 60)
    m.set("blank", "", 60)
    m.set("old", "v", -1)
    m.set("obj", {"a": 1}, 60)
    out = OutSpec("value", ["stored"])
    for key, want, written, not_found in [("live", "v", True, False), ("blank", "", True, False),
                                          ("old", None, False, True), ("none", None, False, True)]:
        ctx = MapContext()
        if not_found:
            with pytest.raises(ServiceError) as ei:
                get(ctx, Specs([InSpec("key", value=key), out]))
            assert ei.value.status == 404 and ei.value.code == "not_found"
        else:
            get(ctx, Specs([InSpec("key", value=key), out]))
        assert ("stored" in ctx._data) is written and ctx.get("stored") == want, key
    ctx = MapContext()
    key = InSpec("key", value="live")
    with pytest.raises(ValueError):
        get(ctx, Specs([out]))
    with pytest.raises(TypeError):
        get(ctx, Specs([InSpec("key", value="obj"), out]))
    init(ErrModel())
    with pytest.raises(RuntimeError, match="down"):
        get(ctx, Specs([key, out]))
    init(None)
    with pytest.raises(RuntimeError):
        get(ctx, Specs([key, out]))


def test_delete():
    m = new_memory_session()
    init(m)
    m.set("k", "v", 60)
    ctx = MapContext()
    delete(ctx, Specs([InSpec("key", value="k")]))
    assert m.get("k") == (False, None)
    with pytest.raises(ValueError):
        delete(ctx, Specs())
    init(None)
    with pytest.raises(RuntimeError):
        delete(ctx, Specs([InSpec("key", value="k")]))


def test_new_memory():
    assert new_memory_session().get("none") == (False, None)


def test_memory_get():
    m = new_memory_session()
    m.set("live", "v", 60)
    m.set("blank", "", 60)
    m.set("old", "v", -1)
    assert m.get("live") == (True, "v")
    assert m.get("blank") == (True, "")
    assert m.get("old") == (False, None)
    assert m.get("none") == (False, None)


def test_memory_set():
    m = new_memory_session()
    m.set("k", {"a": 1}, 60)
    assert m._store["k"][0] == '{"a":1}'
    assert m.get("k") == (True, {"a": 1})
    with pytest.raises(TypeError):
        m.set("bad", object(), 60)


def test_memory_delete():
    m = new_memory_session()
    m.set("k", "v", 60)
    m.delete("k")
    assert m.get("k") == (False, None)
    m.delete("none")


def test_memory_expiry():
    m = new_memory_session()
    m.set("k2", "data", 0.001)
    time.sleep(0.005)
    assert m.get("k2") == (False, None)


def test_memory_set_get_delete():
    m = new_memory_session()
    m.set("k1", "hello", 10)
    assert m.get("k1") == (True, "hello")
    m.delete("k1")
    assert m.get("k1") == (False, None)


def test_memory_set_overwrite():
    m = new_memory_session()
    m.set("k3", "v1", 10)
    m.set("k3", "v2", 10)
    assert m.get("k3") == (True, "v2")


def test_memory_struct_value():
    m = new_memory_session()
    data = {"user": "alice", "role": "admin"}
    m.set("k4", data, 10)
    assert m.get("k4") == (True, data)
