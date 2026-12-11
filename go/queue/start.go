//ff:func feature=queue type=util control=sequence
//ff:what Start — 메시지 처리를 시작한다 (Backend 가 Starter 면 위임, 아니면 ctx 취소까지 대기)
package queue

import "context"

// Start begins processing queued messages. It blocks until the context is
// cancelled (or Close is called). For backends that do not implement Starter
// this only blocks on ctx.Done (memory semantics).
func Start(ctx context.Context) error {
	mu.RLock()
	b := backend
	mu.RUnlock()

	innerCtx, c := context.WithCancel(ctx)
	mu.Lock()
	cancel = c
	done = make(chan struct{})
	d := done
	mu.Unlock()

	defer close(d)

	if s, ok := b.(Starter); ok {
		return s.Start(innerCtx)
	}
	<-innerCtx.Done()
	return nil
}
