import os

import pytest
from toulmin import InSpec, MapContext, Specs

from tangostd.errors import Funcs, ServiceError, new, response, with_details, wrap


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_response():
    ctx = MapContext()
    with pytest.raises(ServiceError) as ei:
        response(ctx, Specs([InSpec("code", value=403), InSpec("message", value="exam_close")]))
    assert ei.value.status == 403 and ei.value.message == "exam_close"
    with pytest.raises(Exception) as ei:
        response(ctx, Specs())
    assert not isinstance(ei.value, ServiceError)
    with pytest.raises(Exception) as ei:
        response(ctx, Specs([InSpec("code", value=400)]))
    assert str(ei.value) != ""


def test_service_error():
    e = new(400, "bad", "Bad request")
    assert str(e) == "Bad request" and e.status == 400 and e.code == "bad"


def test_wrap_preserves_cause():
    root = RuntimeError("root cause")
    e = wrap(500, "internal_error", "Internal error", root)
    assert e.__cause__ is root and e.unwrap() is root


def test_with_details_attaches():
    e = with_details(new(422, "invalid", "Invalid"), {"field": "email"})
    assert e.details == {"field": "email"}


def test_with_details_nil_safe():
    assert with_details(None, {"x": 1}) is None


def test_service_error_unwrap():
    root = RuntimeError("root cause")
    assert ServiceError(cause=root).unwrap() is root
    assert ServiceError().unwrap() is None
