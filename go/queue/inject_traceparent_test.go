//ff:func feature=queue type=util control=sequence
//ff:what TestInjectTraceparent — 빈 값은 ctx 그대로, traceparent 는 SpanContext 로 복원 (extract 와 왕복)
package queue

import (
	"context"
	"testing"

	"go.opentelemetry.io/otel"
	"go.opentelemetry.io/otel/propagation"
	"go.opentelemetry.io/otel/trace"
)

func TestInjectTraceparent(t *testing.T) {
	otel.SetTextMapPropagator(propagation.TraceContext{})

	ctx := context.Background()
	if injectTraceparent(ctx, "") != ctx {
		t.Fatal("empty traceparent should return the same ctx")
	}

	traceID, _ := trace.TraceIDFromHex("0af7651916cd43dd8448eb211c80319c")
	spanID, _ := trace.SpanIDFromHex("b7ad6b7169203331")
	sc := trace.NewSpanContext(trace.SpanContextConfig{TraceID: traceID, SpanID: spanID, TraceFlags: trace.FlagsSampled, Remote: true})
	tp := extractTraceparent(trace.ContextWithSpanContext(ctx, sc))

	got := trace.SpanContextFromContext(injectTraceparent(ctx, tp))
	if !got.IsValid() || got.TraceID() != traceID || got.SpanID() != spanID {
		t.Fatalf("round trip from %q: %v", tp, got)
	}
}
