//ff:func feature=cache type=util control=sequence
//ff:what TestMemoryCacheGet — live/blank key → found and decoded; absent or expired → not found, dst untouched; undecodable → error
package cache

import (
	"context"
	"testing"
	"time"
)

func TestMemoryCacheGet(t *testing.T) {
	m := NewMemoryCache()
	ctx := context.Background()
	_ = m.Set(ctx, "live", "v", time.Minute)
	_ = m.Set(ctx, "blank", "", time.Minute)
	_ = m.Set(ctx, "old", "v", -time.Second)
	got := "keep"
	if found, err := m.Get(ctx, "live", &got); !found || err != nil || got != "v" {
		t.Fatalf("live = %q, %v, %v", got, found, err)
	}
	got = "keep"
	if found, err := m.Get(ctx, "blank", &got); !found || err != nil || got != "" {
		t.Fatalf("blank = %q, %v, %v", got, found, err)
	}
	got = "keep"
	if found, err := m.Get(ctx, "old", &got); found || err != nil || got != "keep" {
		t.Fatalf("expired = %q, %v, %v", got, found, err)
	}
	if found, err := m.Get(ctx, "none", &got); found || err != nil || got != "keep" {
		t.Fatalf("absent = %q, %v, %v", got, found, err)
	}
	var n int
	if found, err := m.Get(ctx, "live", &n); !found || err == nil {
		t.Fatalf("string into int: found %v, err %v", found, err)
	}
}
