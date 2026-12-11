from __future__ import annotations

from toulmin import Context, Specs, opt_arg

from .browser_of import _browser_of
from .device_of import _device_of
from .os_of import _os_of
from .truncate_utf8 import _truncate_utf8


def describe(ctx: Context, specs: Specs) -> None:
    """요청 클라이언트를 기술하는 do(Go Describe). 입력 ip·user-agent는 선택(없으면 "").

    출력 info는 dict: ip(최대 45바이트), user-agent(앞뒤 공백 제거, 최대 512바이트),
    browser, os, device-type. 흔한 브라우저·시스템만 알아보며 GeoIP는 하지 않는다.
    """
    ip = opt_arg(ctx, specs, "ip", str)
    ua = opt_arg(ctx, specs, "user-agent", str)
    ua = _truncate_utf8(ua.strip(), 512)
    os = _os_of(ua)
    specs.set(ctx, "info", {
        "ip": _truncate_utf8(ip, 45),
        "user-agent": ua,
        "browser": _browser_of(ua),
        "os": os,
        "device-type": _device_of(ua, os),
    })
