//ff:func feature=queue type=util control=iteration dimension=1
//ff:what TestPublish — 미초기화 오류, 구독자 전달(여러 토픽), 구독자 없음, delay·priority 전달, 입력(null payload 포함)·직렬화·핸들러 오류
package queue

import (
	"context"
	"errors"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestPublish(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	Close()
	defer Close()

	if err := Publish(ctx, toulmin.Backing{in("topic", "t"), in("payload", "data")}); err != ErrNotInitialized {
		t.Fatalf("before init: %v", err)
	}

	if err := Init(context.Background(), "memory"); err != nil {
		t.Fatal(err)
	}
	results := map[string]string{}
	Subscribe("topic.a", func(_ context.Context, msg []byte) error { results["a"] = string(msg); return nil })
	Subscribe("topic.b", func(_ context.Context, msg []byte) error { results["b"] = string(msg); return nil })
	if err := Publish(ctx, toulmin.Backing{in("topic", "topic.a"), in("payload", map[string]string{"hello": "world"})}); err != nil {
		t.Fatal(err)
	}
	if err := Publish(ctx, toulmin.Backing{in("topic", "topic.b"), in("payload", "beta"), in("delay", int64(30)), in("priority", "high")}); err != nil {
		t.Fatal(err)
	}
	if results["a"] != `{"hello":"world"}` || results["b"] != `"beta"` {
		t.Fatalf("results: %v", results)
	}
	if err := Publish(ctx, toulmin.Backing{in("topic", "no.subscriber"), in("payload", "x")}); err != nil {
		t.Fatalf("no subscriber: %v", err)
	}
	boom := errors.New("boom")
	Subscribe("fail", func(context.Context, []byte) error { return boom })
	if err := Publish(ctx, toulmin.Backing{in("topic", "fail"), in("payload", 1)}); !errors.Is(err, boom) {
		t.Fatalf("handler error: %v", err)
	}

	for name, backing := range map[string]toulmin.Backing{
		"missing topic":   {in("payload", "x")},
		"missing payload": {in("topic", "t")},
		"bad delay":       {in("topic", "t"), in("payload", "x"), in("delay", "30")},
		"bad priority":    {in("topic", "t"), in("payload", "x"), in("priority", int64(1))},
		"marshal":         {in("topic", "t"), in("payload", make(chan int))},
	} {
		if err := Publish(ctx, backing); err == nil {
			t.Fatalf("%s: want error", name)
		}
	}

	fb := &fakeBackend{}
	SetBackend(fb)
	if err := Publish(ctx, toulmin.Backing{in("topic", "t"), in("payload", "x"), in("delay", int64(30)), in("priority", "low")}); err != nil {
		t.Fatal(err)
	}
	if fb.topic != "t" || fb.data != `"x"` || fb.cfg != (PublishConfig{Delay: 30, Priority: "low"}) {
		t.Fatalf("fake: %+v", fb)
	}
	if err := Publish(ctx, toulmin.Backing{in("topic", "t"), in("payload", int64(1))}); err != nil || fb.data != "1" || fb.cfg != (PublishConfig{Priority: "normal"}) {
		t.Fatalf("defaults: %v %+v", err, fb)
	}
	if err := Publish(ctx, toulmin.Backing{in("topic", "t"), in("payload", nil)}); err == nil {
		t.Fatal("null payload: want error")
	}
}
