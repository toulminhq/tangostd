"""state — toulmin 반박 그래프 위의 상태 전이 틀(Go tangostd/state). 전이마다 그래프 하나,
예외는 반박 간선, Mermaid 그림은 자동 생성."""
from .expiry_spec import ExpirySpec
from .funcs import Funcs
from .is_current_state import is_current_state
from .is_expired import is_expired
from .is_owner import is_owner
from .machine import Machine, new_machine
from .owner_spec import OwnerSpec
from .trace_result import TraceResult
from .transition_context import TransitionContext
from .transition_request import TransitionRequest

__all__ = ["ExpirySpec", "Funcs", "Machine", "OwnerSpec", "TraceResult", "TransitionContext",
           "TransitionRequest", "is_current_state", "is_expired", "is_owner", "new_machine"]
