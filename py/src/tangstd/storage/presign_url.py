from __future__ import annotations

from tangine import Context, Specs, arg, opt_arg

from .new_s3_client import _new_s3_client


def presign_url(ctx: Context, specs: Specs) -> None:
    """서명 URL do(Go PresignURL): bucket/key GET을 expires-in초(선택; 0 이하·없음은
    3600) 동안 쓸 수 있게 서명해 출력 "url"에 쓴다. endpoint는 선택(MinIO 등)."""
    bucket = arg(ctx, specs, "bucket", str)
    key = arg(ctx, specs, "key", str)
    expires_in = opt_arg(ctx, specs, "expires-in", int)
    endpoint = opt_arg(ctx, specs, "endpoint", str)
    region = arg(ctx, specs, "region", str)
    client = _new_s3_client(endpoint, region)
    if expires_in <= 0:
        expires_in = 3600
    url = client.generate_presigned_url("get_object", Params={"Bucket": bucket, "Key": key},
                                        ExpiresIn=expires_in)
    specs.set(ctx, "url", url)
