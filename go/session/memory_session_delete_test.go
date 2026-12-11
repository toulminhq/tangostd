//ff:func feature=session type=util control=sequence
//ff:what TestMemorySessionDelete — removes a key; deleting an absent key is not an error
package session

import (
	"context"
	"testing"
	"time"
)

func TestMemorySessionDelete(t *testing.T) {
	m := NewMemorySession()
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
