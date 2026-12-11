//ff:func feature=file type=util control=sequence
//ff:what TestInit — Init sets the model the dos use
package file

import "testing"

func TestInit(t *testing.T) {
	m := NewLocalFile(t.TempDir())
	Init(m)
	if defaultModel != m {
		t.Fatalf("defaultModel = %v, want %v", defaultModel, m)
	}
}
