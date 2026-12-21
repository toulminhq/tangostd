from __future__ import annotations

from typing import Any

from tangine import Context, Specs, arg

from .same_ip import _same_ip
from .specs import IPListSpec


def is_ip_in_list(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsIPInList): client-ip가 IP 목록에 있으면 +1, 아니면 -1.
    목록은 입력 list 또는 IPListSpec(우선). 주소는 IP로 비교한다(_same_ip).
    입력이 없거나 형이 틀리면 -1과 입력 오류."""
    try:
        ls = specs.find("IPListSpec")
        items = ls.list if isinstance(ls, IPListSpec) else arg(ctx, specs, "list", list)
        client_ip = arg(ctx, specs, "client-ip", str)
    except (ValueError, TypeError) as e:
        return -1, e
    for ip in items:
        if isinstance(ip, str) and _same_ip(ip, client_ip):
            return 1, None
    return -1, None
