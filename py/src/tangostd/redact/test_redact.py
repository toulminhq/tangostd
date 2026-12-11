import os

from tangostd.redact import DEFAULT_KEYS, REDACTED, Funcs, replace_attr


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_default_keys_kebab():
    fn = replace_attr(DEFAULT_KEYS)
    for k in ["refresh-token", "Access-Token", "password-hash", "secret-enc", "id-token", "id_token",
              "client_secret", "Cookie", "Set-Cookie", "private-key"]:
        assert fn(None, (k, "v"))[1] == REDACTED, k
    for k in ["user-id", "email", "op"]:
        assert fn(None, (k, "v"))[1] == "v", k


def test_replace_attr_custom_key():
    fn = replace_attr({"national_id": True})
    assert fn(None, ("national_id", "123-45-6789"))[1] == REDACTED
    assert fn(None, ("password", "x"))[1] == "x"


def test_replace_attr_preserves_non_sensitive():
    assert replace_attr(DEFAULT_KEYS)(None, ("op", "Login")) == ("op", "Login")


def test_replace_attr_masks_sensitive_key():
    assert replace_attr(DEFAULT_KEYS)(None, ("password", "plaintext"))[1] == REDACTED


def test_replace_attr_masks_uppercase_key():
    assert replace_attr(DEFAULT_KEYS)(None, ("Authorization", "Bearer xxx")) == ("Authorization", REDACTED)
