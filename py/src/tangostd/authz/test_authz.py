import os

import pytest

from tangostd.authz import Funcs, OwnershipMapping, init, ownerships
from tangostd.authz.init import _state


@pytest.fixture(autouse=True)
def reset():
    yield
    _state["policy"], _state["ownerships"] = None, None


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_init(monkeypatch):
    from toulmin import MapContext, Specs, InSpec
    from tangostd.authz import check

    ctx = MapContext()
    specs = Specs([InSpec("action", value="read"), InSpec("resource", value="doc")])
    monkeypatch.setenv("DISABLE_AUTHZ", "1")
    init(None, None)
    assert check(ctx, specs)[0] == 1
    monkeypatch.delenv("DISABLE_AUTHZ")
    assert check(ctx, specs)[0] == -1
    init(lambda c, s: (1, None), None)
    assert check(ctx, specs)[0] == 1
    assert check(ctx, Specs([]))[0] == -1
    with pytest.raises(ValueError):
        init(None, None)
    assert check(ctx, specs)[0] == -1
    for verdict in [(0.5, None), (1, ValueError()), (True, None), (-1, None)]:
        init(lambda c, s: verdict, None)
        assert check(ctx, specs)[0] == -1


def test_ownerships(monkeypatch):
    monkeypatch.setenv("DISABLE_AUTHZ", "1")
    maps = [OwnershipMapping("gig", "gigs", "client_id"), OwnershipMapping("proposal", "proposals", "freelancer_id")]
    init(None, maps)
    got = ownerships()
    assert len(got) == 2 and got[1].column == "freelancer_id"
