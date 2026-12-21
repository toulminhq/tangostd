from __future__ import annotations

import posixpath

from tangine import Context, Specs

from .content_type_of import _content_type_of
from .file_data import FileData
from .has_dot_dot import _has_dot_dot
from .opt_strings import _opt_strings


def _base(p: str) -> str:
    # Go filepath.Base(유닉스): 끝의 "/"를 떼고 마지막 요소. 빈 경로는 ".".
    p = p.rstrip("/")
    if p == "":
        return "/"
    return posixpath.basename(p) or "."


def _read_file_data(ctx: Context, specs: Specs) -> FileData:
    """path 또는 content(하나만), filename(기본: path의 base), content-type(기본:
    filename 확장자), disposition("attachment" 기본 또는 "inline")을 읽는다.
    ".." 요소가 있는 path는 오류다."""
    s = _opt_strings(ctx, specs, "path", "content", "filename", "content-type", "disposition")
    _, has_content = specs.get(ctx, "content")
    f = FileData(path=s["path"], filename=s["filename"], content_type=s["content-type"],
                 disposition=s["disposition"])
    if (f.path == "") == (not has_content):
        raise ValueError("response: File: give exactly one of path and content")
    if _has_dot_dot(f.path):
        raise ValueError(f'response: File: path "{f.path}" has a ".." element')
    if has_content:
        f.content = s["content"].encode("utf-8", "surrogateescape")
    elif f.filename == "":
        f.filename = _base(f.path)
    if f.content_type == "":
        f.content_type = _content_type_of(f.filename)
    if f.disposition == "":
        f.disposition = "attachment"
    if f.disposition not in ("attachment", "inline"):
        raise ValueError(f'response: File: disposition "{f.disposition}" is not attachment or inline')
    return f


