//ff:func feature=queue type=util control=sequence
//ff:what TestPublishWithTx — Go context 에 트랜잭션이 있으면 PublishTx 경로, 없으면(nil 포함) 바로 발행, memory 는 tx 면 아무것도 내보내지 않음
package queue

import (
	"context"
	"errors"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestPublishWithTx(t *testing.T) {
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	backing := toulmin.Backing{in("topic", "order.created"), in("payload", 7), in("delay", int64(5)), in("priority", "high")}
	txCtx := goContext{WithTx(context.Background(), "tx1"), toulmin.NewContext()}
	Close()
	defer Close()

	// memory: a transaction-bound publish is unsupported and dispatches
	// nothing, so the op fails and its rollback leaves no message behind.
	if err := Init(context.Background(), "memory"); err != nil {
		t.Fatal(err)
	}
	delivered := 0
	Subscribe("order.created", func(context.Context, []byte) error { delivered++; return nil })
	if err := Publish(txCtx, backing); !errors.Is(err, ErrTxUnsupported) || delivered != 0 {
		t.Fatalf("memory with tx: err=%v delivered=%d", err, delivered)
	}
	noTx := goContext{WithTx(context.Background(), nil), toulmin.NewContext()}
	if err := Publish(noTx, backing); err != nil || delivered != 1 {
		t.Fatalf("memory nil tx: err=%v delivered=%d", err, delivered)
	}

	// durable stand-in: the tx reaches Backend.PublishTx with the options;
	// without a tx, Backend.Publish gets the message and no tx.
	fb := &fakeBackend{}
	SetBackend(fb)
	if err := Publish(txCtx, backing); err != nil {
		t.Fatal(err)
	}
	if fb.tx != "tx1" || fb.topic != "order.created" || fb.data != "7" || fb.cfg != (PublishConfig{Delay: 5, Priority: "high"}) {
		t.Fatalf("with tx: %+v", fb)
	}
	fb2 := &fakeBackend{}
	SetBackend(fb2)
	if err := Publish(toulmin.NewContext(), backing); err != nil || fb2.tx != nil || fb2.data != "7" {
		t.Fatalf("plain toulmin Context: %v %+v", err, fb2)
	}
	fb2.err = errors.New("tx down")
	if err := Publish(txCtx, backing); !errors.Is(err, fb2.err) || fb2.tx != "tx1" {
		t.Fatalf("PublishTx error: %v %+v", err, fb2)
	}
}
