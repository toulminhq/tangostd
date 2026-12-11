//ff:func feature=queue type=util control=sequence
//ff:what TestSetBackend — 상태가 비어 있으면 핸들러 맵을 만들고, 이미 등록된 핸들러는 유지한다
package queue

import (
	"context"
	"testing"
)

func TestSetBackend(t *testing.T) {
	Close()
	defer Close()

	fb := &fakeBackend{}
	SetBackend(fb)
	if !inited || backend != fb || handlers == nil {
		t.Fatal("fresh SetBackend: state not set")
	}

	Subscribe("t", func(context.Context, []byte) error { return nil })
	SetBackend(&fakeBackend{})
	if len(handlers["t"]) != 1 {
		t.Fatal("handlers lost across SetBackend")
	}
}
