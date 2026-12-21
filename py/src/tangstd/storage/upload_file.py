from __future__ import annotations

from tangine import Context, Specs, arg, opt_arg

from .new_s3_client import _new_s3_client


def upload_file(ctx: Context, specs: Specs) -> None:
    """객체 올리기 do(Go UploadFile): data를 content-type으로 bucket/key에 두고 객체
    URL을 출력 "url"에 쓴다 — https://<bucket>.s3.<region>.amazonaws.com/<key>, 또는
    endpoint(선택; MinIO 등)가 있으면 <endpoint>/<bucket>/<key>."""
    bucket = arg(ctx, specs, "bucket", str)
    key = arg(ctx, specs, "key", str)
    data = arg(ctx, specs, "data", bytes)
    content_type = arg(ctx, specs, "content-type", str)
    endpoint = opt_arg(ctx, specs, "endpoint", str)
    region = arg(ctx, specs, "region", str)
    client = _new_s3_client(endpoint, region)
    client.put_object(Bucket=bucket, Key=key, Body=data, ContentType=content_type)
    url = f"https://{bucket}.s3.{region}.amazonaws.com/{key}"
    if endpoint:
        url = f"{endpoint}/{bucket}/{key}"
    specs.set(ctx, "url", url)
