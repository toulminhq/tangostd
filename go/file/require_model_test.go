//ff:func feature=file type=util control=sequence
//ff:what TestRequireModel — errors before Init, returns the model after Init
package file

import "testing"

func TestRequireModel(t *testing.T) {
	Init(nil)
	if _, err := requireModel(); err == nil {
		t.Fatal("expected error before Init")
	}
	m := NewLocalFile(t.TempDir())
	Init(m)
	got, err := requireModel()
	if err != nil || got != m {
		t.Fatalf("got %v, %v", got, err)
	}
}
