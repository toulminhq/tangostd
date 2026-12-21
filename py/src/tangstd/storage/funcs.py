from tangine import FuncEntry, Registry

from .delete_file import delete_file
from .presign_url import presign_url
from .upload_file import upload_file

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "UploadFile": FuncEntry(fn=upload_file, usage="""
in:
  bucket: string
  key: string
  data: "[]byte"
  content-type: string
  endpoint: string
  region: string
out:
  url: string
"""),
    "DeleteFile": FuncEntry(fn=delete_file, usage="""
in:
  bucket: string
  key: string
  endpoint: string
  region: string
"""),
    "PresignURL": FuncEntry(fn=presign_url, usage="""
in:
  bucket: string
  key: string
  expires-in: int64
  endpoint: string
  region: string
out:
  url: string
"""),
})
