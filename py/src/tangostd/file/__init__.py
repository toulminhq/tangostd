"""file — 주입한 FileModel(로컬 파일 또는 S3)로 파일을 올리고 내려받고 지우는 do
(Go tangostd/file)."""
from .default_model import init
from .delete import delete
from .download import download
from .file_model import FileModel
from .funcs import Funcs
from .new_local_file import new_local_file
from .new_s3_file import new_s3_file
from .upload import upload

__all__ = ["FileModel", "Funcs", "delete", "download", "init", "new_local_file", "new_s3_file", "upload"]
