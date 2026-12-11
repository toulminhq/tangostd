import os

import pytest
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.client import Funcs, describe
from tangostd.client.browser_of import _browser_of
from tangostd.client.device_of import _device_of
from tangostd.client.os_of import _os_of
from tangostd.client.truncate_utf8 import _truncate_utf8

# 실제 User-Agent와 기대하는 브라우저, OS, 기기 종류.
UA_SAMPLES = [
    ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "Windows", "desktop"),
    ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 Edg/131.0.0.0", "Edge", "Windows", "desktop"),
    ("Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Safari/605.1.15", "Safari", "macOS", "desktop"),
    ("Mozilla/5.0 (X11; Linux x86_64; rv:133.0) Gecko/20100101 Firefox/133.0", "Firefox", "Linux", "desktop"),
    ("Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Mobile/15E148 Safari/604.1", "Safari", "iOS", "mobile"),
    ("Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) CriOS/131.0.6778.73 Mobile/15E148 Safari/604.1", "Chrome", "iOS", "mobile"),
    ("Mozilla/5.0 (iPad; CPU OS 17_0 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/17.0 Mobile/15E148 Safari/604.1", "Safari", "iOS", "tablet"),
    ("Mozilla/5.0 (Linux; Android 14; SM-S928N) AppleWebKit/537.36 (KHTML, like Gecko) SamsungBrowser/26.0 Chrome/122.0.0.0 Mobile Safari/537.36", "Samsung Internet", "Android", "mobile"),
    ("Mozilla/5.0 (Linux; Android 13; SM-X710) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "Android", "tablet"),
    ("Mozilla/5.0 (X11; CrOS x86_64 14541.0.0) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "ChromeOS", "desktop"),
    ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 OPR/115.0.0.0", "Opera", "Windows", "desktop"),
    ("hurl/6.0.0", "Hurl", "", ""),
    ("curl/8.5.0", "curl", "", ""),
    ("", "", "", ""),
    ("something-unknown", "", "", ""),
]


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_browser_of():
    for ua, browser, _, _ in UA_SAMPLES:
        assert _browser_of(ua) == browser, ua


def test_os_of():
    for ua, _, o, _ in UA_SAMPLES:
        assert _os_of(ua) == o, ua


def test_device_of():
    for ua, _, o, device in UA_SAMPLES:
        assert _device_of(ua, o) == device, ua


def test_truncate_utf8():
    assert _truncate_utf8("abc", 5) == "abc" and _truncate_utf8("abcdef", 3) == "abc"
    long = "가" * 300  # 900바이트, 글자당 3바이트
    got = _truncate_utf8(long, 512)
    assert len(got.encode()) == 510 and long.startswith(got)


def test_describe():
    ctx = MapContext()
    ctx.set("client", {"ip": "1" * 60, "user-agent": "  " + UA_SAMPLES[4][0] + " "})
    out = OutSpec("info", ["session", "client"])
    specs = Specs([InSpec("ip", ["client", "ip"]), InSpec("user-agent", ["client", "user-agent"]), out])
    describe(ctx, specs)
    info = ctx.get("session")["client"]
    assert len(info["ip"]) == 45 and info["user-agent"] == UA_SAMPLES[4][0]
    assert (info["browser"], info["os"], info["device-type"]) == ("Safari", "iOS", "mobile")
    describe(ctx, Specs([out]))
    info = ctx.get("session")["client"]
    assert info["ip"] == "" and info["browser"] == "" and info["device-type"] == ""
    with pytest.raises(TypeError):
        describe(ctx, Specs([InSpec("ip", value=1)]))
    with pytest.raises(TypeError):
        describe(ctx, Specs([InSpec("user-agent", value=1)]))
