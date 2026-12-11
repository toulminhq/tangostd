from __future__ import annotations

from typing import Any

from jinja2 import StrictUndefined
from jinja2.sandbox import SandboxedEnvironment

_TEXT = SandboxedEnvironment(undefined=StrictUndefined, autoescape=False, keep_trailing_newline=True)
_HTML = SandboxedEnvironment(undefined=StrictUndefined, autoescape=True, keep_trailing_newline=True)


def _render(src: str, data: Any, html: bool) -> str:
    """src를 Jinja2 틀로 data를 넣어 펼친다(Go text/template·html/template 대신).
    data가 dict면 그 키가 틀의 이름이 되고, 아니면 "data"라는 이름 하나로 들어간다.
    html이면 값을 HTML 이스케이프한다. 틀 문법 오류·없는 이름은 오류다."""
    env = _HTML if html else _TEXT
    tmpl = env.from_string(src)
    ctx = data if isinstance(data, dict) else {"data": data}
    return tmpl.render(**ctx)


def _render_body(src: str, data: dict[str, Any] | None) -> str:
    """src를 평문 틀로 data를 넣어 펼친다(Go renderBody, text/template)."""
    return _render(src, data or {}, False)
