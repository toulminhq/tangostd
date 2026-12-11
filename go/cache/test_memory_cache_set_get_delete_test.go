//ff:func feature=cache type=util control=sequence
//ff:what MemoryCache의 Set/Get/Delete 기본 동작을 검증한다
package cache

import (
	"context"
	"testing"
	"time"
)

func TestMemoryCache_SetGetDelete(t *testing.T) {
	c := NewMemoryCache()
	ctx := context.Background()

	if err := c.Set(ctx, "k1", "hello", 10*time.Second); err != nil {
		t.Fatal(err)
	}

	var val string
	found, err := c.Get(ctx, "k1", &val)
	if err != nil {
		t.Fatal(err)
	}
	if !found || val != "hello" {
		t.Errorf("expected %q, got %q (found %v)", "hello", val, found)
	}

	if err := c.Delete(ctx, "k1"); err != nil {
		t.Fatal(err)
	}

	found, err = c.Get(ctx, "k1", &val)
	if err != nil {
		t.Fatal(err)
	}
	if found {
		t.Error("expected not found after delete")
	}
}
