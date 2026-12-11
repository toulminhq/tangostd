//ff:func feature=session type=util control=sequence
//ff:what MemorySession에 구조체 값을 저장하고 같은 꼴로 디코딩해 조회하는 동작을 검증한다
package session

import (
	"context"
	"testing"
	"time"
)

func TestMemorySession_StructValue(t *testing.T) {
	s := NewMemorySession()
	ctx := context.Background()

	data := map[string]string{"user": "alice", "role": "admin"}
	if err := s.Set(ctx, "k4", data, 10*time.Second); err != nil {
		t.Fatal(err)
	}

	var val map[string]string
	found, err := s.Get(ctx, "k4", &val)
	if err != nil {
		t.Fatal(err)
	}
	if !found || val["user"] != "alice" || val["role"] != "admin" {
		t.Errorf("expected %v, got %v (found %v)", data, val, found)
	}
}
