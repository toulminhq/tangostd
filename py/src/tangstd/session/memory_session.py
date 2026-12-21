from ..cache.memory_cache import new_memory_cache
from .session_model import SessionModel


def new_memory_session() -> SessionModel:
    """Create an independent in-memory session store."""
    return new_memory_cache()
