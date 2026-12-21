from tangine import FuncEntry, Registry

from .check_totp import check_totp
from .generate_backup_codes import generate_backup_codes
from .hash_backup_code import hash_backup_code
from .new_totp_secret import new_totp_secret

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "NewTotpSecret": FuncEntry(fn=new_totp_secret, usage="""
in:
  user-id: int64
  account-name: string
  issuer: string
  key-env: string
  domain: string
out:
  secret: string
  secret-enc: string
  otpauth-uri: string
"""),
    "CheckTotp": FuncEntry(fn=check_totp, usage="""
in:
  user-id: int64
  secret-enc: string
  code: string
  last-used-step: int64
  key-env: string
  domain: string
out:
  failed: bool
  step: int64
"""),
    "GenerateBackupCodes": FuncEntry(fn=generate_backup_codes, usage="""
in:
  user-id: int64
  key-env: string
  domain: string
out:
  codes: "[]string"
  hashes: "[]string"
"""),
    "HashBackupCode": FuncEntry(fn=hash_backup_code, usage="""
in:
  user-id: int64
  code: string
  key-env: string
  domain: string
out:
  hash: string
"""),
})
