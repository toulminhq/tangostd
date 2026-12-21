from tangine import FuncEntry, Registry

from .fetch_tokeninfo import fetch_tokeninfo
from .validate_claims import validate_claims

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "FetchTokeninfo": FuncEntry(fn=fetch_tokeninfo, usage="""
in:
  id-token: string
  base-url-env: string
out:
  tokeninfo: map[string]any
"""),
    "ValidateClaims": FuncEntry(fn=validate_claims, usage="""
in:
  tokeninfo: map[string]any
  client-id-env: string
out:
  google: map[string]any
"""),
})
