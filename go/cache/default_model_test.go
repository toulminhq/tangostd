//ff:func feature=cache type=util control=sequence
//ff:what TestInit — Init installs the package model used by the do functions
package cache

import "testing"

func TestInit(t *testing.T) {
	m := NewMemoryCache()
	Init(m)
	if defaultModel != m {
		t.Fatal("Init did not set defaultModel")
	}
}
