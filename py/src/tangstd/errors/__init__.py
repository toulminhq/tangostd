"""errors — 서비스 표준 오류 ServiceError와 TANGDOWN 거절 do(Go tangstd/errors)."""
from .funcs import Funcs
from .new import new
from .response import response
from .service_error import ServiceError
from .with_details import with_details
from .wrap import wrap

__all__ = ["Funcs", "ServiceError", "new", "response", "with_details", "wrap"]
