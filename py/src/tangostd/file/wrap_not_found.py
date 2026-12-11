from __future__ import annotations

from tangostd import errors

from .is_not_found import _is_not_found


def _wrap_not_found(err: BaseException) -> BaseException:
    """저장소가 "없음"을 알리면 errors.wrap(404, "not_found", "file not found", err),
    그 밖의 오류는 그대로 돌려준다."""
    if _is_not_found(err):
        return errors.wrap(404, "not_found", "file not found", err)
    return err
