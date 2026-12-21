from __future__ import annotations

from typing import Any, BinaryIO

from .is_not_found import _is_not_found


class _S3File:
    """AWS S3 FileModel(Go s3File). client는 boto3 S3 클라이언트다."""

    def __init__(self, client: Any, bucket: str):
        self.client = client
        self.bucket = bucket

    def upload(self, key: str, body: BinaryIO) -> None:
        self.client.put_object(Bucket=self.bucket, Key=key, Body=body)

    def download(self, key: str) -> BinaryIO:
        return self.client.get_object(Bucket=self.bucket, Key=key)["Body"]

    def delete(self, key: str) -> None:
        """bucket에서 key를 지운다. 없는 키(NoSuchKey 또는 404)는 오류가 아니다(멱등)."""
        try:
            self.client.delete_object(Bucket=self.bucket, Key=key)
        except Exception as e:
            if not _is_not_found(e):
                raise
