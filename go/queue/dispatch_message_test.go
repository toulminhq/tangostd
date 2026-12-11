//ff:func feature=queue type=util control=sequence
//ff:what TestDispatchMessage — 핸들러 없음 done, 모두 성공 done, 하나라도 실패 failed
package queue

import (
	"context"
	"errors"
	"testing"
)

func TestDispatchMessage(t *testing.T) {
	ctx := context.Background()
	var got string
	hs := map[string][]func(ctx context.Context, msg []byte) error{
		"ok":   {func(_ context.Context, msg []byte) error { got = string(msg); return nil }},
		"fail": {func(context.Context, []byte) error { return errors.New("boom") }},
	}
	if s := dispatchMessage(ctx, hs, "none", nil); s != "done" {
		t.Fatalf("none: %s", s)
	}
	if s := dispatchMessage(ctx, hs, "ok", []byte("m")); s != "done" || got != "m" {
		t.Fatalf("ok: %s %q", s, got)
	}
	if s := dispatchMessage(ctx, hs, "fail", nil); s != "failed" {
		t.Fatalf("fail: %s", s)
	}
}
