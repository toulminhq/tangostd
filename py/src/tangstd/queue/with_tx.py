from __future__ import annotations

from typing import Any

from tangine import Context


class _TxContext:
    """ctx에 호출자의 트랜잭션을 실은 tangine Context(Go context.WithValue(ctx, txKey{}, tx)).
    get·set은 감싼 ctx에 넘긴다."""

    def __init__(self, ctx: Context, tx: Any) -> None:
        self._ctx = ctx
        self.tx = tx

    def get(self, key: str, default: Any = None) -> Any:
        return self._ctx.get(key, default)

    def set(self, key: str, value: Any) -> None:
        self._ctx.set(key, value)


def with_tx(ctx: Context, tx: Any) -> Context:
    """ctx를 감싸 열린 트랜잭션 tx를 싣는다(Go WithTx). publish do가 이 결과(로 감싼
    Context)를 받으면 Backend.publish 대신 Backend.publish_tx로 tx 안에서 넣어, 롤백이
    메시지도 취소한다(outbox). tx는 드라이버 중립이고, None이면 트랜잭션이 없다."""
    return _TxContext(ctx, tx)  # type: ignore[return-value]


def _tx_of(ctx: Any) -> Any:
    """ctx에 실린 tx. 여러 번 감쌌으면 가장 바깥(가장 나중에 실은) 것(Go ctx.Value처럼). 없으면 None."""
    return ctx.tx if isinstance(ctx, _TxContext) else None
