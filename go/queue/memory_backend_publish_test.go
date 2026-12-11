//ff:func feature=queue type=util control=sequence
//ff:what TestMemoryBackendPublish — 핸들러를 순서대로 동기 호출하고 첫 오류에서 멈춘다; 핸들러 없으면 nil
package queue

import (
	"context"
	"errors"
	"testing"
)

func TestMemoryBackendPublish(t *testing.T) {
	Close()
	defer Close()
	if err := Init(context.Background(), "memory"); err != nil {
		t.Fatal(err)
	}
	m := &memoryBackend{}
	ctx := context.Background()
	if err := m.Publish(ctx, "none", nil, PublishConfig{}); err != nil {
		t.Fatalf("none: %v", err)
	}

	var calls []string
	boom := errors.New("boom")
	Subscribe("t", func(_ context.Context, msg []byte) error { calls = append(calls, "1:"+string(msg)); return nil })
	Subscribe("t", func(context.Context, []byte) error { calls = append(calls, "2"); return boom })
	Subscribe("t", func(context.Context, []byte) error { calls = append(calls, "3"); return nil })
	if err := m.Publish(ctx, "t", []byte("m"), PublishConfig{Delay: 30, Priority: "high"}); !errors.Is(err, boom) {
		t.Fatalf("err: %v", err)
	}
	if len(calls) != 2 || calls[0] != "1:m" {
		t.Fatalf("calls: %v", calls)
	}
}
