//ff:func feature=file type=util control=sequence
//ff:what TestNewLocalFile — returns a localFile rooted at the given directory
package file

import "testing"

func TestNewLocalFile(t *testing.T) {
	f, ok := NewLocalFile("/srv/up").(*localFile)
	if !ok || f.root != "/srv/up" {
		t.Fatalf("got %#v", f)
	}
}
