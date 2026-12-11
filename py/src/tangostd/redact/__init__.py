"""redact — 로그 속성의 민감한 값 가리기(Go tangostd/redact)."""
from .default_keys import DEFAULT_KEYS
from .funcs import Funcs
from .replace_attr import REDACTED, replace_attr

__all__ = ["DEFAULT_KEYS", "Funcs", "REDACTED", "replace_attr"]
