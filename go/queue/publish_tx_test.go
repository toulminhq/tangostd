//ff:func feature=queue type=util control=sequence
//ff:what TestPublishTx — 미초기화 오류, memory 는 ErrTxUnsupported, 직렬화 오류, 외부 Backend 에 tx·옵션 전달
package queue

import (
	"context"
	"errors"
	"testing"
)

func TestPublishTx(t *testing.T) {
	ctx := context.Background()
	Close()
	defer Close()

	if err := PublishTx(ctx, nil, "t", map[string]string{"k": "v"}); !errors.Is(err, ErrNotInitialized) {
		t.Fatalf("not initialized: %v", err)
	}
	if err := Init(ctx, "memory"); err != nil {
		t.Fatal(err)
	}
	if err := PublishTx(ctx, nil, "t", map[string]string{"k": "v"}); !errors.Is(err, ErrTxUnsupported) {
		t.Fatalf("memory: %v", err)
	}
	if err := PublishTx(ctx, nil, "t", make(chan int)); err == nil {
		t.Fatal("marshal: want error")
	}

	fb := &fakeBackend{}
	SetBackend(fb)
	if err := PublishTx(ctx, "tx1", "order.created", 7, WithDelay(5), WithPriority("high")); err != nil {
		t.Fatal(err)
	}
	if fb.tx != "tx1" || fb.topic != "order.created" || fb.data != "7" || fb.cfg != (PublishConfig{Delay: 5, Priority: "high"}) {
		t.Fatalf("fake: %+v", fb)
	}
}
