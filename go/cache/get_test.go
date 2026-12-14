//ff:func feature=cache type=util control=iteration dimension=1
//ff:what TestGet — 값 있음·빈 값은 out value에 쓰고, 없음·만료는 쓰지 않고 오류도 없다; 입력·디코딩·모델 오류와 Init 전은 error
package cache

import (
	"context"
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestGet(t *testing.T) {
	m := NewMemoryCache()
	Init(m)
	bg := context.Background()
	_ = m.Set(bg, "live", "v", time.Minute)
	_ = m.Set(bg, "blank", "", time.Minute)
	_ = m.Set(bg, "old", "v", -time.Second)
	_ = m.Set(bg, "obj", map[string]int{"a": 1}, time.Minute)
	out := toulmin.OutSpec{Name: "value", Path: []string{"cached"}}
	cases := []struct {
		key     string
		want    any
		written bool
	}{
		{"live", "v", true},
		{"blank", "", true},
		{"old", nil, false},
		{"none", nil, false},
	}
	for _, c := range cases {
		ctx := toulmin.NewContext()
		if err := Get(ctx, toulmin.Backing{toulmin.InSpec{Name: "key", Value: c.key}, out}); err != nil {
			t.Fatalf("%s: %v", c.key, err)
		}
		if got, ok := ctx.Get("cached"); ok != c.written || got != c.want {
			t.Fatalf("%s: value = %#v (written %v), want %#v (written %v)", c.key, got, ok, c.want, c.written)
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
