//ff:func feature=cache type=util control=sequence
//ff:what TestMemoryCacheDelete — removes a key; deleting an absent key is not an error
package cache

import (
	"context"
	"testing"
	"time"
)

func TestMemoryCacheDelete(t *testing.T) {
	m := NewMemoryCache()
	ctx := context.Background()
	_ = m.Set(ctx, "k", "v", time.Minute)
	if err := m.Delete(ctx, "k"); err != nil {
		t.Fatal(err)
	}
	var got string
	if found, _ := m.Get(ctx, "k", &got); found {
		t.Fatalf("after delete = %q", got)
	}
	if err := m.Delete(ctx, "none"); err != nil {
		t.Fatal(err)
	}
}
