from __future__ import annotations


def _contains_string(items: list[str], want: str) -> bool:
    """want가 items 중 하나와 정확히 같은지(Go containsString)."""
    return any(item == want for item in items)
