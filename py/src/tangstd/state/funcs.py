from tangine import FuncEntry, Registry

from .is_current_state import is_current_state
from .is_expired import is_expired
from .is_owner import is_owner

# TANGDOWN 문서가 부를 수 있는 함수(Go Funcs). expires-at은 형 있는 Spec ExpirySpec으로도 받는다.
# IsCurrentState·IsOwner가 비교하는 상태·ID는 문자열·수이고 값으로 같다(5 = "5").
Funcs = Registry({
    "IsCurrentState": FuncEntry(fn=is_current_state, usage="""
in:
  from: any
  current-state: any
"""),
    "IsExpired": FuncEntry(fn=is_expired, usage="""
in:
  expires-at: time.Time
"""),
    "IsOwner": FuncEntry(fn=is_owner, usage="""
in:
  user-id: any
  resource-owner-id: any
"""),
})
