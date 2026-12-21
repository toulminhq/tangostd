from tangine import FuncEntry, Registry

from .generate_slug import generate_slug
from .sanitize_html import sanitize_html
from .truncate_text import truncate_text

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "GenerateSlug": FuncEntry(fn=generate_slug, usage="""
in:
  text: string
out:
  slug: string
"""),
    "SanitizeHTML": FuncEntry(fn=sanitize_html, usage="""
in:
  html: string
out:
  sanitized: string
"""),
    "TruncateText": FuncEntry(fn=truncate_text, usage="""
in:
  text: string
  max-length: int64
  suffix: string
out:
  truncated: string
"""),
})
