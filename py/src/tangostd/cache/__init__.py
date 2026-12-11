"""cache — TTL 기반 key-value 캐시(Go tangostd/cache). 백엔드는 init으로 주입한다(DB가 아닌 것)."""
from .cache_model import CacheModel
from .default_model import init
from .delete import delete
from .funcs import Funcs
from .get import get
from .memory_cache import new_memory_cache
from .set import set

__all__ = ["CacheModel", "Funcs", "delete", "get", "init", "new_memory_cache", "set"]
