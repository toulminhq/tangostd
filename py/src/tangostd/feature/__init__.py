"""feature — 기능 플래그 rule, 기준 Spec, Flags(Go tangostd/feature).

net/http 미들웨어 Inject·Require와 그 부속(ActiveFeatures, ContextFunc)은 옮기지 않았다.
"""
from .flags import FeatureResult, Flags, UserContext, new_flags
from .funcs import Funcs
from .rules import (
    has_attribute, is_beta_user, is_internal_staff, is_legacy_browser, is_region,
    is_user_in_percentage,
)
from .specs import AttributeSpec, PercentageSpec, RegionSpec

__all__ = [
    "AttributeSpec", "FeatureResult", "Flags", "Funcs", "PercentageSpec", "RegionSpec",
    "UserContext", "has_attribute", "is_beta_user", "is_internal_staff", "is_legacy_browser",
    "is_region", "is_user_in_percentage", "new_flags",
]
