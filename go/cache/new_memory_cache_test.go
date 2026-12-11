//ff:func feature=cache type=util control=sequence
//ff:what TestNewMemoryCache — returns an empty in-memory CacheModel
package cache

import (
	"context"
	"testing"
)

func TestNewMemoryCache(t *testing.T) {
	m := NewMemoryCache()
	var got string
	if found, err := m.Get(context.Background(), "none", &got); err != nil || found {
		t.Fatalf("fresh cache Get = %v, %v", found, err)
	}
}
