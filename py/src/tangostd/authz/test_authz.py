import os

import pytest

from tangostd.authz import Funcs, OwnershipMapping, init, ownerships
from tangostd.authz.init import _state


@pytest.fixture(autouse=True)
def reset():
    yield
    _state["policy"], _state["ownerships"] = "", None


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_init(monkeypatch, tmp_path):
    maps = [OwnershipMapping(resource="gig", table="gigs", column="client_id")]
    monkeypatch.setenv("DISABLE_AUTHZ", "1")
    init("", maps)
    assert len(_state["ownerships"]) == 1 and _state["policy"] == ""
    monkeypatch.setenv("DISABLE_AUTHZ", "")
    monkeypatch.setenv("OPA_POLICY_PATH", "")
    with pytest.raises(ValueError):
        init("", None)
    with pytest.raises(OSError):
        init(str(tmp_path / "missing.rego"), None)
    policy = tmp_path / "policy.rego"
    policy.write_text("package authz\n")
    monkeypatch.setenv("OPA_POLICY_PATH", str(policy))
    init("", maps)
    assert _state["policy"] == "package authz\n"


def test_ownerships(monkeypatch):
    monkeypatch.setenv("DISABLE_AUTHZ", "1")
    maps = [OwnershipMapping("gig", "gigs", "client_id"), OwnershipMapping("proposal", "proposals", "freelancer_id")]
    init("", maps)
    got = ownerships()
    assert len(got) == 2 and got[1].column == "freelancer_id"
