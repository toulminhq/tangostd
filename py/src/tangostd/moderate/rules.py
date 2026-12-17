from __future__ import annotations

import math
from typing import Any

from toulmin import Context, Specs, arg, opt_arg

from .model import MinPostsSpec, TrustScoreSpec
from .util import _arg_num, _classify, _spec_of

_INPUT_ERRORS = (ValueError, TypeError)


def classification_exceeds(ctx: Context, specs: Specs) -> tuple[float, Any]:
    try:
        category = arg(ctx, specs, "category", str)
        threshold = _arg_num(ctx, specs, "threshold")
        score = _classify(ctx, specs, category)
        if not math.isfinite(score):
            raise ValueError("invalid classifier score")
        return (1 if score > threshold else -1), score
    except _INPUT_ERRORS as err:
        return -1, err


def _flag(ctx: Context, specs: Specs, name: str) -> tuple[float, Any]:
    try:
        on = opt_arg(ctx, specs, name, bool)
    except _INPUT_ERRORS as e:
        return -1, e
    if not on:
        return -1, None
    return 1, None


def _channel_is(ctx: Context, specs: Specs, want: str) -> tuple[float, Any]:
    try:
        channel_type = arg(ctx, specs, "channel-type", str)
    except _INPUT_ERRORS as e:
        return -1, e
    if channel_type != want:
        return -1, None
    return 1, None


def has_min_posts(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go HasMinPosts): post-count가 최소 게시 수 이상이면 +1. 최소는 MinPostsSpec,
    없으면 min-posts 입력. 입력 오류는 -1과 오류."""
    try:
        count = _arg_num(ctx, specs, "post-count")
        mp = _spec_of(specs, MinPostsSpec)
        min_posts = float(mp.min_posts) if mp is not None else _arg_num(ctx, specs, "min-posts")
    except _INPUT_ERRORS as e:
        return -1, e
    if count < min_posts:
        return -1, None
    return 1, None


def is_adult_channel(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsAdultChannel): 선택 입력 age-gated가 True면 +1. 없으면 False, bool 아님은 -1과 오류."""
    return _flag(ctx, specs, "age-gated")


def is_educational(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsEducational): channel-type이 "education"이면 +1. 입력 오류는 -1과 오류."""
    return _channel_is(ctx, specs, "education")


def is_news_context(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsNewsContext): channel-type이 "news"면 +1. 입력 오류는 -1과 오류."""
    return _channel_is(ctx, specs, "news")


def is_trusted_user(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsTrustedUser): trust-score가 최소 점수 이상이면 +1. 최소는 TrustScoreSpec,
    없으면 min-score 입력. 입력 오류는 -1과 오류."""
    try:
        score = _arg_num(ctx, specs, "trust-score")
        ts = _spec_of(specs, TrustScoreSpec)
        min_score = ts.min_score if ts is not None else _arg_num(ctx, specs, "min-score")
    except _INPUT_ERRORS as e:
        return -1, e
    if score < min_score:
        return -1, None
    return 1, None


def is_verified_user(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsVerifiedUser): 선택 입력 verified가 True면 +1. 없으면 False, bool 아님은 -1과 오류."""
    return _flag(ctx, specs, "verified")
