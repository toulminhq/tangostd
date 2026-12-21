from __future__ import annotations

from botocore.exceptions import ClientError


def _is_not_found(err: BaseException | None) -> bool:
    """err가 S3의 NoSuchKey(오류 코드) 또는 HTTP 404 응답 오류인지."""
    if not isinstance(err, ClientError):
        return False
    code = err.response.get("Error", {}).get("Code", "")
    status = err.response.get("ResponseMetadata", {}).get("HTTPStatusCode")
    return code in ("NoSuchKey", "404") or status == 404
