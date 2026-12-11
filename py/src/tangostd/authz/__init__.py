"""authz — OPA 정책 인가(Go tangostd/authz)의 언어 중립 부분. rule Check는 옮기지 않았다."""
from .funcs import Funcs
from .init import init
from .ownership_mapping import OwnershipMapping
from .ownerships import ownerships

__all__ = ["Funcs", "OwnershipMapping", "init", "ownerships"]
