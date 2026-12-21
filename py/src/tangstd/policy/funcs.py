from tangine import FuncEntry, Registry

from .rule_has_header import has_header
from .rule_is_authenticated import is_authenticated
from .rule_is_in_role import is_in_role
from .rule_is_ip_in_list import is_ip_in_list
from .rule_is_owner import is_owner
from .rule_is_rate_limited import is_rate_limited

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
# header, role, list 기준은 HeaderSpec, RoleSpec, IPListSpec으로도 받는다.
Funcs = Registry({
    "HasHeader": FuncEntry(fn=has_header, usage="""
in:
  header: string
  headers: map[string]string
"""),
    "IsAuthenticated": FuncEntry(fn=is_authenticated, usage="""
in:
  user: any
"""),
    "IsIPInList": FuncEntry(fn=is_ip_in_list, usage="""
in:
  list: "[]string"
  client-ip: string
"""),
    "IsInRole": FuncEntry(fn=is_in_role, usage="""
in:
  user: any
  user-role: any
  role: any
"""),
    "IsOwner": FuncEntry(fn=is_owner, usage="""
in:
  user: any
  user-id: any
  resource-owner: any
"""),
    "IsRateLimited": FuncEntry(fn=is_rate_limited, usage="""
in:
  rate-limiter: RateLimiter
  client-ip: string
"""),
})
