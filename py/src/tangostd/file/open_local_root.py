from __future__ import annotations

import os
import posixpath

from tangostd import errors


def _is_local(key: str) -> bool:
    """Go filepath.IsLocal(유닉스): 비지 않고, 절대 경로가 아니고, 정리하면 ".."로
    시작하지 않는 상대 경로."""
    if key == "" or posixpath.isabs(key) or key.startswith("\\") or (len(key) > 1 and key[1] == ":"):
        return False
    n = posixpath.normpath(key)
    return n != ".." and not n.startswith("../")


def _open_local_root(root: str, key: str, create: bool) -> str:
    """key가 root 안의 경로인지 보고(아니면 400 ServiceError) root/key의 OS 경로를
    돌려준다. Go os.Root를 대신해 경로의 심볼릭 링크를 모두 풀어 root 밖으로
    나가면 오류로 한다. create면 root 폴더를 먼저 만들고(upload), 아니면 root가
    없을 때 FileNotFoundError다."""
    if not _is_local(key):
        raise errors.new(400, "bad_request", "invalid file key")
    if create:
        os.makedirs(root, 0o755, exist_ok=True)
    if not os.path.exists(root):
        raise FileNotFoundError(2, "no such file or directory", root)
    if not os.path.isdir(root):
        raise NotADirectoryError(20, "not a directory", root)
    real_root = os.path.realpath(root)
    path = os.path.join(root, *key.split("/"))
    real = os.path.realpath(path)
    if os.path.commonpath([real_root, real]) != real_root:
        raise PermissionError(1, "path escapes from parent", key)
    return path
