from __future__ import annotations

from typing import Any

from . import state
from .apply_publish_opts import _apply_publish_opts
from .errors import NotInitializedError
from .marshal_json import _marshal_json
from .publish_config import PublishOption


def publish_tx(ctx: Any, tx: Any, topic: str, payload: Any, *opts: PublishOption) -> None:
    """호출자의 트랜잭션 안에서 payload를 topic에 넣는다(Go PublishTx). tx는 드라이버
    중립이고 지금 Backend가 형을 확인한다. memory 백엔드는 TxUnsupportedError.
    커밋하면 폴러에 보이고 롤백하면 흔적이 없다. 커밋·롤백은 호출자 몫이다.
    init 전이면 NotInitializedError, JSON 직렬화 실패는 TypeError·ValueError."""
    with state._mu:
        if not state._inited:
            raise NotInitializedError()
        b = state._backend
    cfg = _apply_publish_opts(opts)
    data = _marshal_json(payload)
    b.publish_tx(ctx, tx, topic, data, cfg)
