from tangine import FuncEntry, Registry

from .delete import delete
from .download import download
from .upload import upload

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "Upload": FuncEntry(fn=upload, usage="""
in:
  key: string
  body: string
out:
  key: string
"""),
    "Download": FuncEntry(fn=download, usage="""
in:
  key: string
out:
  body: string
"""),
    "Delete": FuncEntry(fn=delete, usage="""
in:
  key: string
"""),
})
