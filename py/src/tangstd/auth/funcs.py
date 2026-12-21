from tangine import FuncEntry, Registry

from .generate_reset_token import generate_reset_token
from .hash_password import hash_password
from .hash_refresh_token import hash_refresh_token
from .issue_token import issue_token
from .new_opaque_token import new_opaque_token
from .refresh_rotate import refresh_rotate
from .refresh_token import refresh_token
from .verify_password import verify_password
from .verify_token import verify_token

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "HashPassword": FuncEntry(fn=hash_password, usage="""
in:
  password: string
out:
  hashed-password: string
"""),
    "VerifyPassword": FuncEntry(fn=verify_password, usage="""
in:
  password-hash: string
  password: string
"""),
    "GenerateResetToken": FuncEntry(fn=generate_reset_token, usage="""
out:
  token: string
  hash: string
"""),
    "NewOpaqueToken": FuncEntry(fn=new_opaque_token, usage="""
out:
  token: string
  hash: string
"""),
    "IssueToken": FuncEntry(fn=issue_token, usage="""
in:
  claims: any
out:
  access-token: string
  expires-at: time.Time
"""),
    "RefreshToken": FuncEntry(fn=refresh_token, usage="""
in:
  claims: any
out:
  refresh-token: string
  expires-at: time.Time
  hash: string
"""),
    "HashRefreshToken": FuncEntry(fn=hash_refresh_token, usage="""
in:
  token: string
out:
  hash: string
"""),
    "VerifyToken": FuncEntry(fn=verify_token, usage="""
in:
  token: string
out:
  claims: map[string]any
"""),
    "RefreshRotate": FuncEntry(fn=refresh_rotate, usage="""
in:
  refresh-token: string
out:
  claims: map[string]any
  old-hash: string
  access-token: string
  refresh-token: string
  refresh-hash: string
  expires-at: time.Time
"""),
})
