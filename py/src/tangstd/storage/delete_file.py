from __future__ import annotations

from botocore.exceptions import ClientError
from tangine import Context, Specs, arg, opt_arg

from .is_not_found import _is_not_found
from .new_s3_client import _new_s3_client


def delete_file(ctx: Context, specs: Specs) -> None:
    """객체 삭제 do(Go DeleteFile): bucket/key를 지운다. endpoint(선택; MinIO 등).
    입력이 없거나 클라이언트 준비·DeleteObject가 실패하면 오류. 이미 없는
    키(NoSuchKey 또는 404)는 성공이라 삭제는 멱등이다."""
    bucket = arg(ctx, specs, "bucket", str)
    key = arg(ctx, specs, "key", str)
    endpoint = opt_arg(ctx, specs, "endpoint", str)
    region = arg(ctx, specs, "region", str)
    client = _new_s3_client(endpoint, region)
    try:
        client.delete_object(Bucket=bucket, Key=key)
    except ClientError as e:
        if not _is_not_found(e):
            raise
