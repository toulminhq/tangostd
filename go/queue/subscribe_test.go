//ff:func feature=queue type=util control=iteration dimension=1
//ff:what TestSubscribe — 한 토픽에 여러 핸들러를 등록 순서대로 쌓는다
package queue

import (
	"context"
	"testing"
)

func TestSubscribe(t *testing.T) {
	Close()
	defer Close()
	if err := Init(context.Background(), "memory"); err != nil {
		t.Fatal(err)
	}
	var order []int
	Subscribe("t", func(context.Context, []byte) error { order = append(order, 1); return nil })
	Subscribe("t", func(context.Context, []byte) error { order = append(order, 2); return nil })
	if len(handlers["t"]) != 2 {
		t.Fatalf("handlers: %d", len(handlers["t"]))
	}
	for _, h := range handlers["t"] {
		_ = h(context.Background(), nil)
	}
	if len(order) != 2 || order[0] != 1 || order[1] != 2 {
		t.Fatalf("order: %v", order)
	}
}
