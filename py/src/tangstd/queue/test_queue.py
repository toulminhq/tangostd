from __future__ import annotations

import os
import threading

import pytest
from opentelemetry import trace
from opentelemetry.trace import NonRecordingSpan, SpanContext, TraceFlags
from tangine import InSpec, MapContext, Specs

from . import state
from .close import close
from .dispatch_message import _dispatch_message
from .errors import NotInitializedError, TxUnsupportedError, UnknownBackendError
from .extract_traceparent import _extract_traceparent
from .funcs import Funcs
from .init import init
from .inject_traceparent import _inject_traceparent
from .publish import publish
from .publish_config import PublishConfig
from .publish_tx import publish_tx
from .set_backend import set_backend
from .start import start
from .subscribe import subscribe
from .with_delay import with_delay
from .with_priority import with_priority
from .with_tx import with_tx

_TRACE_ID = 0x0AF7651916CD43DD8448EB211C80319C
_SPAN_ID = 0xB7AD6B7169203331


def _in(name, v):
    return InSpec(name, value=v)


class _FakeBackend:
    """Go fakeBackend: 마지막 발행을 기록하고 err가 있으면 올린다. start는 started를
    켜고 stop을 기다린 뒤 err를 올린다."""

    def __init__(self, err=None, started=None):
        self.topic = self.data = None
        self.tx = None
        self.cfg = None
        self.err = err
        self.started = started

    def publish(self, ctx, topic, data, cfg):
        self.topic, self.data, self.cfg = topic, data.decode(), cfg
        if self.err:
            raise self.err

    def publish_tx(self, ctx, tx, topic, data, cfg):
        self.tx, self.topic, self.data, self.cfg = tx, topic, data.decode(), cfg
        if self.err:
            raise self.err

    def start(self, stop):
        self.started.set()
        stop.wait()
        if self.err:
            raise self.err


@pytest.fixture(autouse=True)
def _reset():
    close()
    yield
    close()


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_apply_publish_opts():
    from .apply_publish_opts import _apply_publish_opts
    assert _apply_publish_opts([]) == PublishConfig(priority="normal")
    assert _apply_publish_opts([with_delay(5), with_priority("low")]) == PublishConfig(5, "low")


def test_init():
    with pytest.raises(UnknownBackendError):
        init("postgres")
    assert not state._inited
    init("memory")
    assert state._inited and state._handlers is not None and state._backend is not None


def test_set_backend():
    fb = _FakeBackend()
    set_backend(fb)
    assert state._inited and state._backend is fb and state._handlers is not None
    subscribe("t", lambda ctx, msg: None)
    set_backend(_FakeBackend())
    assert len(state._handlers["t"]) == 1


def test_subscribe():
    init("memory")
    order = []
    subscribe("t", lambda ctx, msg: order.append(1))
    subscribe("t", lambda ctx, msg: order.append(2))
    assert len(state._handlers["t"]) == 2
    for h in state._handlers["t"]:
        h(None, b"")
    assert order == [1, 2]


def test_dispatch_message():
    got = []

    def fail(ctx, msg):
        raise RuntimeError("boom")

    hs = {"ok": [lambda ctx, msg: got.append(msg)], "fail": [fail]}
    assert _dispatch_message(None, hs, "none", b"") == "done"
    assert _dispatch_message(None, hs, "ok", b"m") == "done" and got == [b"m"]
    assert _dispatch_message(None, hs, "fail", b"") == "failed"


def test_publish():
    ctx = MapContext()
    with pytest.raises(NotInitializedError):
        publish(ctx, Specs([_in("topic", "t"), _in("payload", "data")]))
    init("memory")
    results = {}
    subscribe("topic.a", lambda c, msg: results.__setitem__("a", msg.decode()))
    subscribe("topic.b", lambda c, msg: results.__setitem__("b", msg.decode()))
    publish(ctx, Specs([_in("topic", "topic.a"), _in("payload", {"hello": "world"})]))
    publish(ctx, Specs([_in("topic", "topic.b"), _in("payload", "beta"), _in("delay", 30), _in("priority", "high")]))
    assert results == {"a": '{"hello":"world"}', "b": '"beta"'}
    publish(ctx, Specs([_in("topic", "no.subscriber"), _in("payload", "x")]))
    boom = RuntimeError("boom")

    def fail(c, msg):
        raise boom

    subscribe("fail", fail)
    with pytest.raises(RuntimeError) as ei:
        publish(ctx, Specs([_in("topic", "fail"), _in("payload", 1)]))
    assert ei.value is boom

    for specs in ([_in("payload", "x")], [_in("topic", "t")],
                  [_in("topic", "t"), _in("payload", "x"), _in("delay", "30")],
                  [_in("topic", "t"), _in("payload", "x"), _in("priority", 1)],
                  [_in("topic", "t"), _in("payload", object())]):
        with pytest.raises((ValueError, TypeError)):
            publish(ctx, Specs(specs))

    fb = _FakeBackend()
    set_backend(fb)
    publish(ctx, Specs([_in("topic", "t"), _in("payload", "x"), _in("delay", 30), _in("priority", "low")]))
    assert fb.topic == "t" and fb.data == '"x"' and fb.cfg == PublishConfig(30, "low")
    publish(ctx, Specs([_in("topic", "t"), _in("payload", 1)]))
    assert fb.data == "1" and fb.cfg == PublishConfig(priority="normal")
    with pytest.raises(ValueError):
        publish(ctx, Specs([_in("topic", "t"), _in("payload", None)]))


def test_publish_json_like_go():
    fb = _FakeBackend()
    set_backend(fb)
    publish(MapContext(), Specs([_in("topic", "t"), _in("payload", {"b": "<&>", "a": "한", "c": b"\x01"})]))
    assert fb.data == '{"a":"한","b":"\\u003c\\u0026\\u003e","c":"AQ=="}'


def test_publish_with_tx():
    specs = Specs([_in("topic", "order.created"), _in("payload", 7), _in("delay", 5), _in("priority", "high")])
    tx_ctx = with_tx(MapContext(), "tx1")
    init("memory")
    delivered = []
    subscribe("order.created", lambda c, msg: delivered.append(msg))
    with pytest.raises(TxUnsupportedError):
        publish(tx_ctx, specs)
    assert delivered == []
    publish(with_tx(MapContext(), None), specs)
    assert len(delivered) == 1

    fb = _FakeBackend()
    set_backend(fb)
    publish(tx_ctx, specs)
    assert fb.tx == "tx1" and fb.topic == "order.created" and fb.data == "7" and fb.cfg == PublishConfig(5, "high")
    fb2 = _FakeBackend()
    set_backend(fb2)
    publish(MapContext(), specs)
    assert fb2.tx is None and fb2.data == "7"
    fb2.err = RuntimeError("tx down")
    with pytest.raises(RuntimeError) as ei:
        publish(tx_ctx, specs)
    assert ei.value is fb2.err and fb2.tx == "tx1"


def test_with_tx_delegates():
    inner = MapContext()
    c = with_tx(inner, "tx")
    c.set("k", 1)
    assert inner.get("k") == 1 and c.get("k") == 1 and c.get("none", 2) == 2


def test_publish_tx():
    with pytest.raises(NotInitializedError):
        publish_tx(None, None, "t", {"k": "v"})
    init("memory")
    with pytest.raises(TxUnsupportedError):
        publish_tx(None, None, "t", {"k": "v"})
    with pytest.raises(TypeError):
        publish_tx(None, None, "t", object())
    fb = _FakeBackend()
    set_backend(fb)
    publish_tx(None, "tx1", "order.created", 7, with_delay(5), with_priority("high"))
    assert fb.tx == "tx1" and fb.topic == "order.created" and fb.data == "7" and fb.cfg == PublishConfig(5, "high")


def test_start():
    init("memory")
    stop = threading.Event()
    stop.set()
    start(stop)

    boom = RuntimeError("boom")
    fb = _FakeBackend(err=boom, started=threading.Event())
    set_backend(fb)
    stop2 = threading.Event()
    errs = []

    def run():
        try:
            start(stop2)
        except Exception as e:
            errs.append(e)

    t = threading.Thread(target=run)
    t.start()
    assert fb.started.wait(10)
    stop2.set()
    t.join(10)
    assert errs == [boom]


def test_close():
    close()
    fb = _FakeBackend(started=threading.Event())
    set_backend(fb)
    errs = []
    returned = threading.Event()

    def run():
        try:
            start()
        except Exception as e:
            errs.append(e)
        returned.set()

    threading.Thread(target=run).start()
    assert fb.started.wait(10)
    close()
    assert returned.wait(1) and errs == []
    assert not state._inited and state._handlers is None and state._backend is None
    assert state._cancel is None and state._done is None


def _span_ctx():
    sc = SpanContext(_TRACE_ID, _SPAN_ID, is_remote=True, trace_flags=TraceFlags(TraceFlags.SAMPLED))
    return trace.set_span_in_context(NonRecordingSpan(sc))


def test_extract_traceparent():
    from opentelemetry.context import Context as OtelContext
    assert _extract_traceparent(OtelContext()) == ""
    got = _extract_traceparent(_span_ctx())
    assert "0af7651916cd43dd8448eb211c80319c" in got and "b7ad6b7169203331" in got


def test_inject_traceparent():
    from opentelemetry.context import Context as OtelContext
    ctx = OtelContext()
    assert _inject_traceparent(ctx, "") is ctx
    tp = _extract_traceparent(_span_ctx())
    got = trace.get_current_span(_inject_traceparent(ctx, tp)).get_span_context()
    assert got.is_valid and got.trace_id == _TRACE_ID and got.span_id == _SPAN_ID
