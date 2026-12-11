//ff:func feature=queue type=util control=sequence
//ff:what Close — 폴링 루프를 중지하고 Start 반환을 기다린 뒤 전역 상태를 해제한다
package queue

// Close stops the polling loop (if any), waits for Start to return, and
// resets package state.
func Close() error {
	mu.Lock()
	c := cancel
	d := done
	mu.Unlock()

	if c != nil {
		c()
	}
	if d != nil {
		<-d
	}

	mu.Lock()
	inited = false
	handlers = nil
	backend = nil
	cancel = nil
	done = nil
	mu.Unlock()

	return nil
}
