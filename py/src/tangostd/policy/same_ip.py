from __future__ import annotations

import ipaddress


def _parse(a: str):
    try:
        ip = ipaddress.ip_address(a)
    except ValueError:
        return None
    if isinstance(ip, ipaddress.IPv6Address) and ip.ipv4_mapped is not None:
        return ip.ipv4_mapped
    return ip


def _same_ip(a: str, b: str) -> bool:
    """a와 b가 같은 주소인지(Go sameIP). "::ffff:10.0.0.1"은 "10.0.0.1"과 같다.
    IP가 아닌 문자열은 같을 때만, 빈 문자열은 어떤 것과도 같지 않다."""
    if a == "" or b == "":
        return False
    pa, pb = _parse(a), _parse(b)
    if pa is None or pb is None:
        return a == b
    return pa == pb
