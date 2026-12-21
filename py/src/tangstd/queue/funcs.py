from tangine import FuncEntry, Registry

from .publish import publish

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "Publish": FuncEntry(fn=publish, usage="""
in:
  topic: string
  payload: any
  delay: int64
  priority: string
"""),
})
