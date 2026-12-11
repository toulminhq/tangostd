//ff:func feature=session type=util control=sequence
//ff:what TestNewMemorySession — returns an empty in-memory CacheModel
package session

import (
	"context"
	"testing"
)

func TestNewMemorySession(t *testing.T) {
	m := NewMemorySession()
	var got string
	if found, err := m.Get(context.Background(), "none", &got); err != nil || found {
		t.Fatalf("fresh session Get = %v, %v", found, err)
	}
}
