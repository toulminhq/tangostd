//ff:func feature=queue type=util control=sequence
//ff:what Subscribe — 토픽 핸들러를 등록한다
package queue

import "context"

// Subscribe registers a handler for the given topic. Handlers of one topic
// run in registration order. Call it after Init or SetBackend.
func Subscribe(topic string, handler func(ctx context.Context, msg []byte) error) {
	mu.Lock()
	defer mu.Unlock()
	handlers[topic] = append(handlers[topic], handler)
}
