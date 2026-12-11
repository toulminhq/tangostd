//ff:func feature=session type=util control=sequence
//ff:what TestInit — Init installs the package model used by the do functions
package session

import "testing"

func TestInit(t *testing.T) {
	m := NewMemorySession()
	Init(m)
	if defaultModel != m {
		t.Fatal("Init did not set defaultModel")
	}
}
