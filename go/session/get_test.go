//ff:func feature=session type=util control=iteration dimension=1
//ff:what TestGet — 값 있음·빈 값은 out value에 쓰고, 없음·만료는 found=false; 입력·디코딩·모델 오류와 Init 전은 error
package session

import (
	"context"
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestGet(t *testing.T) {
	m := NewMemorySession()
	Init(m)
	bg := context.Background()
	_ = m.Set(bg, "live", "v", time.Minute)
	_ = m.Set(bg, "blank", "", time.Minute)
	_ = m.Set(bg, "old", "v", -time.Second)
	_ = m.Set(bg, "obj", map[string]int{"a": 1}, time.Minute)
	out := toulmin.OutSpec{Name: "value", Path: []string{"stored"}}
	presence := toulmin.OutSpec{Name: "found", Path: []string{"present"}}
	for _, c := range []struct {
		key, want string
		found     bool
	}{
		{"live", "v", true}, {"blank", "", true}, {"old", "", false}, {"none", "", false},
	} {
		ctx := toulmin.NewContext()
		ctx.Set("stored", "stale")
		ctx.Set("present", true)
		if err := Get(ctx, toulmin.Backing{toulmin.InSpec{Name: "key", Value: c.key}, out, presence}); err != nil {
			t.Fatal(err)
		}
		if got, ok := ctx.Get("present"); !ok || got != c.found {
			t.Fatalf("%s: found=%v", c.key, got)
		}
		if got, ok := ctx.Get("stored"); !ok || got != c.want {
			t.Fatalf("%s: value=%v", c.key, got)
		}
	}
	ctx := toulmin.NewContext()
	key := toulmin.InSpec{Name: "key", Value: "live"}
	if err := Get(ctx, toulmin.Backing{out}); err == nil {
		t.Fatal("expected missing key error")
	}
	if err := Get(ctx, toulmin.Backing{toulmin.InSpec{Name: "key", Value: "obj"}, out}); err == nil {
		t.Fatal("non-string stored value: want decode error")
	}
	Init(errModel{})
	if err := Get(ctx, toulmin.Backing{key, out}); err == nil {
		t.Fatal("expected model error")
	}
	Init(nil)
	if err := Get(ctx, toulmin.Backing{key, out}); err == nil {
		t.Fatal("before Init: want error")
	}
}
