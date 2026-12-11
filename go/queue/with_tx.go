//ff:func feature=queue type=util control=sequence
//ff:what WithTx — Go context 에 호출자 트랜잭션을 실어 Publish do 가 PublishTx 경로를 타게 한다
package queue

import "context"

// WithTx returns a copy of ctx carrying tx, the caller's open transaction.
// When the toulmin Context passed to the Publish do is (or wraps, see
// toulmin.GoContext) a context.Context derived from the result, Publish
// enqueues through Backend.PublishTx inside tx instead of Backend.Publish, so
// a rollback also cancels the message (outbox atomicity). tx is
// driver-neutral like PublishTx's; a nil tx means no transaction.
func WithTx(ctx context.Context, tx any) context.Context {
	return context.WithValue(ctx, txKey{}, tx)
}
