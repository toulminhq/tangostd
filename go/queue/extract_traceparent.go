//ff:func feature=queue type=util control=sequence
//ff:what extractTraceparent — ctx 의 활성 span 에서 W3C traceparent 값을 꺼낸다
package queue

import (
	"context"

	"go.opentelemetry.io/otel"
	"go.opentelemetry.io/otel/propagation"
)

// extractTraceparent pulls the active span's W3C `traceparent` value out of
// ctx for storage alongside an enqueued message. When no span is active
// (tracing disabled, or the caller hasn't started one), returns "". The
// global TextMapPropagator is consulted so apps that register Baggage or
// other propagators still work — only the `traceparent` key is persisted.
func extractTraceparent(ctx context.Context) string {
	carrier := propagation.MapCarrier{}
	otel.GetTextMapPropagator().Inject(ctx, carrier)
	return carrier["traceparent"]
}
