"""authz — OPA 정책 인가(Go tangostd/authz)의 OPA CLI 연동."""
from .check import check
from .funcs import Funcs
from .init import init
from .ownership_mapping import OwnershipMapping
from .ownerships import ownerships

__all__ = ['check', "Funcs", "OwnershipMapping", "init", "ownerships"]
