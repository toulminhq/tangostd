from tangine import FuncEntry, Registry

from .og_image import og_image
from .thumbnail import thumbnail

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "Thumbnail": FuncEntry(fn=thumbnail, usage="""
in:
  data: "[]byte"
out:
  data: "[]byte"
"""),
    "OgImage": FuncEntry(fn=og_image, usage="""
in:
  data: "[]byte"
out:
  data: "[]byte"
"""),
})
