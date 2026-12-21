from tangine import FuncEntry, Registry

from .response import response

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "Response": FuncEntry(fn=response, usage="""
in:
  code: int64
  message: string
"""),
})
