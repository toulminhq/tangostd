from __future__ import annotations

import os
from typing import Any

from .is_not_found import _is_not_found
from .open_local_root import _open_local_root


def _delete(f: Any, key: str) -> None:
    """root/key를 지운다(Go localFile.Delete, os.Root.Remove). 파일(또는 root)이 없으면
    오류가 아니다(멱등). 빈 폴더는 지우고, 비지 않은 폴더는 오류. root를 벗어나는
    key는 400 오류."""
    try:
        path = _open_local_root(f.root, key, False)
        if os.path.isdir(path) and not os.path.islink(path):
            os.rmdir(path)
        else:
            os.remove(path)
    except Exception as e:
        if not _is_not_found(e):
            raise
