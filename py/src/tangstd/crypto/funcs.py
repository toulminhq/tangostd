from tangine import FuncEntry, Registry

from .decrypt import decrypt
from .encrypt import encrypt
from .generate_otp import generate_otp
from .hash_token import hash_token
from .verify_otp import verify_otp

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "Encrypt": FuncEntry(fn=encrypt, usage="""
in:
  plaintext: string
  key: string
out:
  ciphertext: string
"""),
    "Decrypt": FuncEntry(fn=decrypt, usage="""
in:
  ciphertext: string
  key: string
out:
  plaintext: string
"""),
    "GenerateOTP": FuncEntry(fn=generate_otp, usage="""
in:
  issuer: string
  account-name: string
out:
  secret: string
  url: string
"""),
    "VerifyOTP": FuncEntry(fn=verify_otp, usage="""
in:
  code: string
  secret: string
"""),
    "HashToken": FuncEntry(fn=hash_token, usage="""
in:
  token: string
out:
  hash: string
"""),
})
