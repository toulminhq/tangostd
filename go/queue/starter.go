//ff:type feature=queue type=interface
//ff:what Starter — 자체 폴링 루프를 가진 Backend 가 구현하는 인터페이스
package queue

import "context"

// Starter is implemented by Backends that own a polling loop (e.g. a
// generated postgres backend). memory has no loop — Start blocks until ctx
// is cancelled.
type Starter interface {
	Start(ctx context.Context) error
}
