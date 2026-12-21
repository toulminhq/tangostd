from __future__ import annotations

from typing import BinaryIO, Protocol, runtime_checkable


@runtime_checkable
class FileModel(Protocol):
    """파일·객체 저장소 동작(Go FileModel). Go의 context.Context 인자는 없다."""

    def upload(self, key: str, body: BinaryIO) -> None: ...

    def download(self, key: str) -> BinaryIO: ...

    def delete(self, key: str) -> None: ...
