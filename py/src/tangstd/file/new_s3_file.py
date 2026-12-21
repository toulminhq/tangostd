from __future__ import annotations

from typing import Any

from .file_model import FileModel
from .s3_file import _S3File


def new_s3_file(client: Any, bucket: str) -> FileModel:
    """AWS S3를 쓰는 FileModel을 만든다(Go NewS3File). client는 boto3 S3 클라이언트."""
    return _S3File(client, bucket)
