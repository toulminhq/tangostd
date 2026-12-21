from tangine import FuncEntry, Registry

from .rules import (
    has_attribute, is_beta_user, is_internal_staff, is_legacy_browser, is_region,
    is_user_in_percentage,
)

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
# 기준 입력(region, key/value, percentage)은 RegionSpec, AttributeSpec,
# PercentageSpec으로도 받는다.
Funcs = Registry({
    "IsBetaUser": FuncEntry(fn=is_beta_user, usage="""
in:
  beta: bool
"""),
    "IsInternalStaff": FuncEntry(fn=is_internal_staff, usage="""
in:
  internal: bool
"""),
    "IsRegion": FuncEntry(fn=is_region, usage="""
in:
  user-region: string
  region: string
"""),
    "HasAttribute": FuncEntry(fn=has_attribute, usage="""
in:
  attributes: map[string]any
  key: string
  value: any
"""),
    "IsLegacyBrowser": FuncEntry(fn=is_legacy_browser, usage="""
in:
  legacy-browser: bool
"""),
    "IsUserInPercentage": FuncEntry(fn=is_user_in_percentage, usage="""
in:
  user-id: string
  percentage: float64
"""),
})
