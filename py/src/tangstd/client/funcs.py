from tangine import FuncEntry, Registry

from .describe import describe

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "Describe": FuncEntry(fn=describe, usage="""
in:
  ip: string
  user-agent: string
out:
  info: map[string]any
"""),
})
