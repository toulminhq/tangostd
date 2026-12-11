//ff:func feature=session type=util control=sequence
//ff:what MemorySession의 TTL 만료 동작을 검증한다
package session

import (
	"context"
	"testing"
	"time"
)

func TestMemorySession_Expiry(t *testing.T) {
	s := NewMemorySession()
	ctx := context.Background()

	if err := s.Set(ctx, "k2", "data", 1*time.Millisecond); err != nil {
		t.Fatal(err)
	}

	time.Sleep(5 * time.Millisecond)

	var val string
	found, err := s.Get(ctx, "k2", &val)
	if err != nil {
		t.Fatal(err)
	}
	if found {
		t.Errorf("expected not found after expiry, got %q", val)
	}
}
