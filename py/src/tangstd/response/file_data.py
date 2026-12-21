from __future__ import annotations

from dataclasses import dataclass


@dataclass
class FileData:
    """KindFile 응답의 파일(Go FileData). path(host가 내주는 로컬 파일)와
    content(바이트, 예: file.download의 body) 중 하나만 채운다. filename은 내려받기
    이름(기본: path의 base), content_type은 미디어 형(기본: filename 확장자로,
    없으면 application/octet-stream), disposition은 "attachment"(기본) 또는 "inline"."""

    path: str = ""
    content: bytes | None = None
    filename: str = ""
    content_type: str = ""
    disposition: str = ""
