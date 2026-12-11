//ff:func feature=queue type=util control=sequence
//ff:what injectTraceparent — 저장된 traceparent 로 span context 를 복원한 ctx 를 돌려준다
package queue

import (
	"context"

	"go.opentelemetry.io/otel"
	"go.opentelemetry.io/otel/propagation"
)

// injectTraceparent returns a derived ctx with span context reconstructed
// from a previously persisted `traceparent` string. Empty input returns
// ctx unchanged so callers can pass it blindly after reading a stored
// message. It uses the same global propagator as extractTraceparent.
func injectTraceparent(ctx context.Context, traceparent string) context.Context {
	if traceparent == "" {
		return ctx
	}
	carrier := propagation.MapCarrier{"traceparent": traceparent}
	return otel.GetTextMapPropagator().Extract(ctx, carrier)
}
