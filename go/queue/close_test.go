//ff:func feature=queue type=util control=sequence
//ff:what TestClose — 실행 중인 Start 를 멈추고 반환을 기다린 뒤 상태를 비운다; 빈 상태에서도 안전
package queue

import (
	"context"
	"testing"
)

func TestClose(t *testing.T) {
	if err := Close(); err != nil {
		t.Fatal(err)
	}

	fb := &fakeBackend{started: make(chan struct{})}
	SetBackend(fb)
	errc := make(chan error, 1)
	go func() { errc <- Start(context.Background()) }()
	<-fb.started
	if err := Close(); err != nil {
		t.Fatal(err)
	}
	select {
	case err := <-errc:
		if err != nil {
			t.Fatalf("Start: %v", err)
		}
	default:
		t.Fatal("Close returned before Start")
	}
	if inited || handlers != nil || backend != nil || cancel != nil || done != nil {
		t.Fatal("state not reset")
	}
}
