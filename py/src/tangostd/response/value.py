from __future__ import annotations

from dataclasses import dataclass, field
from http.cookies import Morsel
from typing import Any

from .file_data import FileData
from .kind import Kind


@dataclass
class Value:
    """워크플로가 예약 ctx 키 "response" 아래에 만드는 응답(Go Value).

    kind do(json, json_status, no_content, redirect, file)는 kind를 정하고
    status·body·location·file을 바꾼다. header와 cookie/clear_cookie는 headers와
    cookies에 더하며, 모든 do가 이 둘을 지켜서 부르는 순서와 상관없이 남는다.
    status 0은 host가 operation의 OpenAPI 성공 상태로 답한다는 뜻이다.

    headers는 Go http.Header처럼 정규화한 이름 → 값 목록이고, cookies는 표준
    라이브러리 http.cookies.Morsel 목록이다.
    """

    kind: Kind | str = ""
    status: int = 0
    body: dict[str, Any] | None = None
    location: str = ""
    file: FileData = field(default_factory=FileData)
    headers: dict[str, list[str]] | None = None
    cookies: list[Morsel] | None = None
