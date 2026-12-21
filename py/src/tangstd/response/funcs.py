from tangine import FuncEntry, Registry

from .clear_cookie import clear_cookie
from .cookie import cookie
from .file import file
from .header import header
from .json import json
from .json_status import json_status
from .no_content import no_content
from .redirect import redirect

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록. JSON은 아무 입력 이름이나
# 받는다(in: 와일드카드): 그것이 응답 필드다.
Funcs = Registry({
    "JSON": FuncEntry(fn=json, usage="""
in:
  "*": any
"""),
    "JSONStatus": FuncEntry(fn=json_status, usage="""
in:
  status: int64
  body: map[string]any
"""),
    "NoContent": FuncEntry(fn=no_content),
    "Redirect": FuncEntry(fn=redirect, usage="""
in:
  location: string
  status: int64
"""),
    "File": FuncEntry(fn=file, usage="""
in:
  path: string
  content: string
  filename: string
  content-type: string
  disposition: string
"""),
    "Cookie": FuncEntry(fn=cookie, usage="""
in:
  name: string
  value: string
  max-age: int64
  path: string
  domain: string
  secure: bool
  http-only: bool
  same-site: string
"""),
    "ClearCookie": FuncEntry(fn=clear_cookie, usage="""
in:
  name: string
  path: string
  domain: string
"""),
    "Header": FuncEntry(fn=header, usage="""
in:
  name: string
  value: string
"""),
})
