from __future__ import annotations

from toulmin import Context, Specs, arg, opt_arg

from . import state
from .apply_publish_opts import _apply_publish_opts
from .errors import NotInitializedError
from .marshal_json import _marshal_json
from .with_delay import with_delay
from .with_priority import with_priority
from .with_tx import _tx_of


def publish(ctx: Context, specs: Specs) -> None:
    """발행 do(Go Publish). payload를 JSON으로 직렬화해 배달 선택과 함께 지금 Backend에
    넘긴다. 백엔드(와 memory 핸들러)는 이 ctx를 받는다.

    트랜잭션: ctx가 with_tx로 감싼 것이고 tx가 None이 아니면 Backend.publish_tx로 그
    안에서 넣는다(outbox; memory는 TxUnsupportedError이고 아무것도 배달하지 않는다).
    아니면 Backend.publish로 바로 발행한다.

    입력: topic(string, 필수), payload(any, 필수, null 아님 — JSON 직렬화),
    delay(int64, 선택 — 초, memory는 무시), priority(string, 선택 — "high",
    "normal"(기본), "low", memory는 무시).

    오류: init·set_backend 전이면 NotInitializedError, 빠지거나 형이 틀린 입력,
    JSON 직렬화 실패, 백엔드 예외(memory는 처음 실패한 핸들러의 예외). 구독자 없는
    topic에 발행은 오류가 아니다."""
    with state._mu:
        if not state._inited:
            raise NotInitializedError()
        b = state._backend
    topic = arg(ctx, specs, "topic", str)
    payload = arg(ctx, specs, "payload")
    delay = opt_arg(ctx, specs, "delay", int)
    priority = opt_arg(ctx, specs, "priority", str)
    opts = [with_delay(delay)]
    if priority != "":
        opts.append(with_priority(priority))
    data = _marshal_json(payload)
    tx = _tx_of(ctx)
    if tx is not None:
        b.publish_tx(ctx, tx, topic, data, _apply_publish_opts(opts))
        return
    b.publish(ctx, topic, data, _apply_publish_opts(opts))
