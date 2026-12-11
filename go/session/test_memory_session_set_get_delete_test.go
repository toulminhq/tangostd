//ff:func feature=session type=util control=sequence
//ff:what MemorySession의 Set/Get/Delete 기본 동작을 검증한다
package session

import (
	"context"
	"testing"
	"time"
)

func TestMemorySession_SetGetDelete(t *testing.T) {
	s := NewMemorySession()
	ctx := context.Background()

	if err := s.Set(ctx, "k1", "hello", 10*time.Second); err != nil {
		t.Fatal(err)
	}

	var val string
	found, err := s.Get(ctx, "k1", &val)
	if err != nil {
		t.Fatal(err)
	}
	if !found || val != "hello" {
		t.Errorf("expected %q, got %q (found %v)", "hello", val, found)
	}

	if err := s.Delete(ctx, "k1"); err != nil {
		t.Fatal(err)
	}

	found, err = s.Get(ctx, "k1", &val)
	if err != nil {
		t.Fatal(err)
	}
	if found {
		t.Error("expected not found after delete")
	}
}
