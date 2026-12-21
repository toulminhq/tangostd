from tangine import FuncEntry, Registry

from .delete import delete
from .get import get
from .set import set

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "Set": FuncEntry(fn=set, usage="""
in:
  key: string
  value: string
  ttl: int64
"""),
    "Get": FuncEntry(fn=get, usage="""
in:
  key: string
out:
  found: bool
  value: string
"""),
    "Delete": FuncEntry(fn=delete, usage="""
in:
  key: string
"""),
})
