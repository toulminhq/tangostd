from __future__ import annotations

from collections.abc import Iterable

from .publish_config import PublishConfig, PublishOption


def _apply_publish_opts(opts: Iterable[PublishOption]) -> PublishConfig:
    cfg = PublishConfig(priority="normal")
    for o in opts:
        o(cfg)
    return cfg
