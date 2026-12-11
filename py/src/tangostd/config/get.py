from __future__ import annotations

import os


def get(key: str) -> str:
    """환경 변수 key의 값. 없으면 빈 문자열(Go Get)."""
    return os.environ.get(key, "")
