import os

import pytest

from tangostd.config import Funcs, get, must_get


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_get_env(monkeypatch):
    monkeypatch.setenv("TEST_CONFIG_GET_ENV", "hello")
    assert get("TEST_CONFIG_GET_ENV") == "hello"
    monkeypatch.delenv("TEST_CONFIG_GET_ENV_UNSET", raising=False)
    assert get("TEST_CONFIG_GET_ENV_UNSET") == ""


def test_get_empty(monkeypatch):
    monkeypatch.delenv("TEST_CONFIG_MISSING", raising=False)
    assert get("TEST_CONFIG_MISSING") == ""


def test_must_get_env(monkeypatch):
    monkeypatch.setenv("TEST_CONFIG_MUST_ENV", "value")
    assert must_get("TEST_CONFIG_MUST_ENV") == "value"
    monkeypatch.setenv("TEST_CONFIG_MUST_ENV", "")
    with pytest.raises(RuntimeError):
        must_get("TEST_CONFIG_MUST_ENV")


def test_must_get_panics(monkeypatch):
    monkeypatch.delenv("TEST_CONFIG_PANIC", raising=False)
    with pytest.raises(RuntimeError, match="TEST_CONFIG_PANIC"):
        must_get("TEST_CONFIG_PANIC")
