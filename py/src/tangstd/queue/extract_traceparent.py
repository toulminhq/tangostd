from __future__ import annotations

from opentelemetry import propagate
from opentelemetry.context import Context as OtelContext


def _extract_traceparent(ctx: OtelContext | None = None) -> str:
    """ctx(None이면 지금 OpenTelemetry 컨텍스트)의 활성 스팬에서 W3C traceparent 값을
    꺼낸다(메시지와 함께 저장용). 활성 스팬이 없으면 "". 전역 TextMapPropagator를 써서
    Baggage 등을 등록한 앱도 동작하고, traceparent 키만 남긴다."""
    carrier: dict[str, str] = {}
    propagate.inject(carrier, context=ctx)
    return carrier.get("traceparent", "")
