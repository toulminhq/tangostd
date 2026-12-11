//ff:func feature=queue type=util control=sequence
//ff:what TestExtractTraceparent — 활성 span 이 있으면 traceparent, 없으면 빈 문자열
package queue

import (
	"context"
	"strings"
	"testing"

	"go.opentelemetry.io/otel"
	"go.opentelemetry.io/otel/propagation"
	"go.opentelemetry.io/otel/trace"
)

func TestExtractTraceparent(t *testing.T) {
	otel.SetTextMapPropagator(propagation.TraceContext{})

	if got := extractTraceparent(context.Background()); got != "" {
		t.Fatalf("no span: %q", got)
	}

	traceID, _ := trace.TraceIDFromHex("0af7651916cd43dd8448eb211c80319c")
	spanID, _ := trace.SpanIDFromHex("b7ad6b7169203331")
	sc := trace.NewSpanContext(trace.SpanContextConfig{TraceID: traceID, SpanID: spanID, TraceFlags: trace.FlagsSampled, Remote: true})
	got := extractTraceparent(trace.ContextWithSpanContext(context.Background(), sc))
	if !strings.Contains(got, "0af7651916cd43dd8448eb211c80319c") || !strings.Contains(got, "b7ad6b7169203331") {
		t.Fatalf("with span: %q", got)
	}
}
