//ff:func feature=file type=util control=sequence
//ff:what TestNewS3File — returns an s3File holding the client and bucket
package file

import "testing"

func TestNewS3File(t *testing.T) {
	c := newTestS3Client("http://127.0.0.1:1")
	f, ok := NewS3File(c, "bkt").(*s3File)
	if !ok || f.client != c || f.bucket != "bkt" {
		t.Fatalf("got %#v", f)
	}
}
