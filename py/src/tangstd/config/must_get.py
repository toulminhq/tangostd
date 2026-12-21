from __future__ import annotations

import os


def must_get(key: str) -> str:
    """환경 변수 key의 값. 비어 있으면 RuntimeError(Go MustGet은 panic)."""
    v = os.environ.get(key, "")
    if v == "":
        raise RuntimeError("required env var not set: " + key)
    return v
