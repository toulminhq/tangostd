from __future__ import annotations


def _parse_same_site(s: str) -> str:
    """same-site 입력을 쿠키 SameSite 값으로. 빈 값은 Lax."""
    m = {"": "Lax", "lax": "Lax", "strict": "Strict", "none": "None"}
    v = m.get(s.lower())
    if v is None:
        raise ValueError(f'response: Cookie: same-site "{s}" is not lax, strict or none')
    return v
