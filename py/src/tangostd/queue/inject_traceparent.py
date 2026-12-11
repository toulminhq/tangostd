from __future__ import annotations

from opentelemetry import propagate
from opentelemetry.context import Context as OtelContext


def _inject_traceparent(ctx: OtelContext | None, traceparent: str) -> OtelContext | None:
    """저장해 둔 traceparent로 스팬 컨텍스트를 되살린 컨텍스트를 돌려준다. 빈 값이면 ctx를
    그대로 돌려줘, 저장한 메시지를 읽은 뒤 그냥 넘길 수 있다. _extract_traceparent와 같은
    전역 전파기를 쓴다."""
    if traceparent == "":
        return ctx
    return propagate.extract({"traceparent": traceparent}, context=ctx)
