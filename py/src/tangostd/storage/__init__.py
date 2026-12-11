"""storage — S3 호환 객체 저장소 올리기·지우기·서명 URL do(Go tangostd/storage, boto3)."""
from .delete_file import delete_file
from .funcs import Funcs
from .presign_url import presign_url
from .upload_file import upload_file

__all__ = ["Funcs", "delete_file", "presign_url", "upload_file"]
