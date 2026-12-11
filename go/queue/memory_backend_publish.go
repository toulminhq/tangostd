//ff:func feature=queue type=util control=iteration dimension=1
//ff:what memoryBackend.Publish — 토픽 핸들러를 동기 호출하고 첫 오류에서 멈춘다
package queue

import "context"

// Publish calls the topic's handlers in order and returns the first error.
// Delay and priority are ignored.
func (m *memoryBackend) Publish(ctx context.Context, topic string, data []byte, _ PublishConfig) error {
	mu.RLock()
	hs := handlers[topic]
	mu.RUnlock()
	for _, h := range hs {
		if err := h(ctx, data); err != nil {
			return err
		}
	}
	return nil
}
