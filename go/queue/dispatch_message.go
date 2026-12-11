//ff:func feature=queue type=util control=iteration dimension=1
//ff:what dispatchMessage — 토픽 핸들러에게 메시지를 전달하고 결과 상태(done/failed)를 돌려준다
package queue

import "context"

func dispatchMessage(ctx context.Context, hs map[string][]func(ctx context.Context, msg []byte) error, topic string, payload []byte) string {
	topicHandlers, ok := hs[topic]
	if !ok {
		return "done"
	}
	for _, h := range topicHandlers {
		if err := h(ctx, payload); err != nil {
			return "failed"
		}
	}
	return "done"
}
