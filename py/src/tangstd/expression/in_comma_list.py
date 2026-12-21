from __future__ import annotations


def _in_comma_list(lhs: str, rhs: str) -> bool:
    """tangdown eval.compareIn: rhs를 쉼표로 나눠 공백을 깎은 항목 중 lhs와 같은 것이 있는지.
    빈 항목은 건너뛰므로 ""는 ""나 "a,,b"의 원소가 아니다(Go inCommaList)."""
    for item in rhs.split(","):
        item = item.strip()
        if item != "" and item == lhs:
            return True
    return False
