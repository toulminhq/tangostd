from __future__ import annotations

from dataclasses import dataclass


@dataclass
class TransitionRequest:
    """상태 전이 요청(Go TransitionRequest)."""

    from_: str = ""  # Go From(파이썬 예약어라 from_)
    to: str = ""
    event: str = ""
