from __future__ import annotations

from typing import Any

from toulmin import Context, Specs, arg, opt_arg

from .specs import AttributeSpec, PercentageSpec, RegionSpec
from .util import _arg_num, _hash_percentage, _same_attr, _spec_of

_INPUT_ERRORS = (ValueError, TypeError)


def _flag(ctx: Context, specs: Specs, name: str) -> tuple[float, Any]:
    try:
        on = opt_arg(ctx, specs, name, bool)
    except _INPUT_ERRORS as e:
        return -1, e
    if not on:
        return -1, None
    return 1, None


def is_beta_user(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsBetaUser): 선택 입력 beta가 True면 +1. 없으면 False, bool 아님은 -1과 오류."""
    return _flag(ctx, specs, "beta")


def is_internal_staff(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsInternalStaff): 선택 입력 internal이 True면 +1. 없으면 False, bool 아님은 -1과 오류."""
    return _flag(ctx, specs, "internal")


def is_legacy_browser(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsLegacyBrowser): 선택 입력 legacy-browser가 True면 +1. 없으면 False,
    bool 아님은 -1과 오류."""
    return _flag(ctx, specs, "legacy-browser")


def is_region(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsRegion): user-region이 기준 지역과 같으면 +1. 기준은 RegionSpec,
    없으면 region 입력. 입력 오류는 -1과 오류."""
    try:
        user_region = arg(ctx, specs, "user-region", str)
        rs = _spec_of(specs, RegionSpec)
        region = rs.region if rs is not None else arg(ctx, specs, "region", str)
    except _INPUT_ERRORS as e:
        return -1, e
    if user_region != region:
        return -1, None
    return 1, None


def has_attribute(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go HasAttribute): attributes에 key가 있고 그 값이 value와 같으면(_same_attr) +1.
    key·value는 AttributeSpec, 없으면 key·value 입력(value는 None 가능). 입력 오류는 -1과 오류."""
    try:
        attrs = arg(ctx, specs, "attributes", dict)
        as_ = _spec_of(specs, AttributeSpec)
        if as_ is not None:
            key, value = as_.key, as_.value
        else:
            key = arg(ctx, specs, "key", str)
            value, given = specs.get(ctx, "value")
            if not given:
                raise ValueError('feature: missing input "value"')
    except _INPUT_ERRORS as e:
        return -1, e
    if key not in attrs or not _same_attr(attrs[key], value):
        return -1, None
    return 1, None


def is_user_in_percentage(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsUserInPercentage): user-id의 결정적 해시가 배포 비율보다 작으면 +1.
    비율은 PercentageSpec, 없으면 percentage 입력. 입력 오류는 -1과 오류."""
    try:
        uid = arg(ctx, specs, "user-id", str)
        ps = _spec_of(specs, PercentageSpec)
        pct = ps.percentage if ps is not None else _arg_num(ctx, specs, "percentage")
    except _INPUT_ERRORS as e:
        return -1, e
    if _hash_percentage(uid) >= pct:
        return -1, None
    return 1, None
