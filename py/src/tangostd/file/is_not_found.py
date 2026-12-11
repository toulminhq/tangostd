from __future__ import annotations

from botocore.exceptions import ClientError


def _is_not_found(err: BaseException | None) -> bool:
    """err가 저장소의 "없음"인지: FileNotFoundError(로컬), S3 NoSuchKey(오류 코드)
    또는 HTTP 404 응답 오류(S3). 예외 사슬(__cause__)도 따라간다."""
    seen = set()
    while err is not None and id(err) not in seen:
        seen.add(id(err))
        if isinstance(err, FileNotFoundError):
            return True
        if isinstance(err, ClientError):
            code = err.response.get("Error", {}).get("Code", "")
            status = err.response.get("ResponseMetadata", {}).get("HTTPStatusCode")
            if code in ("NoSuchKey", "404") or status == 404:
                return True
        err = err.__cause__
    return False
