//ff:func feature=queue type=util control=sequence
//ff:what TestStart — memory 는 ctx 취소까지 대기 후 nil, Starter Backend 는 Start 에 위임
package queue

import (
	"context"
	"errors"
	"testing"
)

func TestStart(t *testing.T) {
	Close()
	defer Close()

	if err := Init(context.Background(), "memory"); err != nil {
		t.Fatal(err)
	}
	ctx, stop := context.WithCancel(context.Background())
	stop()
	if err := Start(ctx); err != nil {
		t.Fatalf("memory: %v", err)
	}

	boom := errors.New("boom")
	fb := &fakeBackend{started: make(chan struct{}), err: boom}
	SetBackend(fb)
	ctx2, stop2 := context.WithCancel(context.Background())
	errc := make(chan error, 1)
	go func() { errc <- Start(ctx2) }()
	<-fb.started
	stop2()
	if err := <-errc; !errors.Is(err, boom) {
		t.Fatalf("starter: %v", err)
	}
}
