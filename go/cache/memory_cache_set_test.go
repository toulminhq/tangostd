//ff:func feature=cache type=util control=sequence
//ff:what TestMemoryCacheSet — stores the JSON encoding, which Get decodes back; an unencodable value is an error
package cache

import (
	"context"
	"testing"
	"time"
)

func TestMemoryCacheSet(t *testing.T) {
	m := NewMemoryCache()
	ctx := context.Background()
	if err := m.Set(ctx, "k", map[string]int{"a": 1}, time.Minute); err != nil {
		t.Fatal(err)
	}
	if raw := m.(*memoryCache).store["k"].value; raw != `{"a":1}` {
		t.Fatalf("stored %q", raw)
	}
	var got map[string]int
	if found, err := m.Get(ctx, "k", &got); !found || err != nil || got["a"] != 1 {
		t.Fatalf("decoded %v, %v, %v", got, found, err)
	}
	if err := m.Set(ctx, "bad", make(chan int), time.Minute); err == nil {
		t.Fatal("expected JSON error")
	}
}
