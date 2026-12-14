//ff:func feature=queue type=util control=sequence
//ff:what Publish — do: payload 를 JSON 으로 직렬화해 토픽에 발행한다 (Go context 에 WithTx 트랜잭션이 있으면 PublishTx 경로)
package queue

import (
	"encoding/json"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// Publish is the publish do. It serializes payload to JSON and hands it to
// the active Backend with the delivery options. The Go context passed to the
// backend (and to memory handlers) is toulmin.GoContext(ctx).
//
// Transaction: when that Go context carries a non-nil transaction set by
// WithTx, the message is enqueued with Backend.PublishTx inside it (outbox:
// a rollback cancels the message; the memory backend returns
// ErrTxUnsupported and dispatches nothing). Without one it is published
// directly with Backend.Publish.
//
// Inputs:
//   - topic (string, required)
//   - payload (any, required, not null) — json-marshalled
//   - delay (int64, optional) — delivery delay in seconds; memory ignores it
//   - priority (string, optional) — "high", "normal" (default), "low";
//     memory ignores it
//
// Errors: ErrNotInitialized before Init or SetBackend; missing or mistyped
// input; JSON marshal failure; the backend's error (for memory, the first
// failing handler's error, or ErrTxUnsupported with a transaction). Publishing to a topic without subscribers is not
// an error.
func Publish(ctx toulmin.Context, backing toulmin.Backing) error {
	mu.RLock()
	if !inited {
		mu.RUnlock()
		return ErrNotInitialized
	}
	b := backend
	mu.RUnlock()

	topic, err := toulmin.Arg[string](ctx, backing, "topic")
	if err != nil {
		return err
	}
	payload, err := toulmin.Arg[any](ctx, backing, "payload")
	if err != nil {
		return err
	}
	delay, err := toulmin.OptArg[int64](ctx, backing, "delay")
	if err != nil {
		return err
	}
	priority, err := toulmin.OptArg[string](ctx, backing, "priority")
	if err != nil {
		return err
	}
	opts := []PublishOption{WithDelay(int(delay))}
	if priority != "" {
		opts = append(opts, WithPriority(priority))
	}

	data, err := json.Marshal(payload)
	if err != nil {
		return err
	}
	goCtx := toulmin.GoContext(ctx)
	if tx := goCtx.Value(txKey{}); tx != nil {
		return b.PublishTx(goCtx, tx, topic, data, applyPublishOpts(opts))
	}
	return b.Publish(goCtx, topic, data, applyPublishOpts(opts))
}
