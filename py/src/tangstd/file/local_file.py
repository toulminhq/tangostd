from __future__ import annotations

import os
import shutil
from typing import BinaryIO

from .local_file_delete import _delete
from .open_local_root import _open_local_root


class _LocalFile:
    """로컬 파일 시스템 FileModel(Go localFile)."""

    def __init__(self, root: str):
        self.root = root

    def upload(self, key: str, body: BinaryIO) -> None:
        """body를 root/key에 쓰고 root와 key의 부모 폴더를 만든다. 절대 경로나 root를
        벗어나는 key("..")는 400 오류이고, 심볼릭 링크로도 root를 벗어날 수 없다."""
        path = _open_local_root(self.root, key, True)
        os.makedirs(os.path.dirname(path), 0o755, exist_ok=True)
        _open_local_root(self.root, key, False)  # 폴더를 만든 뒤 다시 본다
        with open(path, "wb") as out:
            shutil.copyfileobj(body, out)

    def download(self, key: str) -> BinaryIO:
        """root/key를 연다. root를 벗어나는 key는 400 오류, 밖으로 가는 심볼릭 링크도 오류."""
        return open(_open_local_root(self.root, key, False), "rb")

    def delete(self, key: str) -> None:
        """root/key를 지운다. 없으면 오류가 아니다(멱등). root를 벗어나는 key는 400 오류."""
        _delete(self, key)
