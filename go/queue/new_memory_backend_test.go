//ff:func feature=queue type=util control=sequence
//ff:what TestNewMemoryBackend — *memoryBackend 를 돌려준다
package queue

import "testing"

func TestNewMemoryBackend(t *testing.T) {
	if _, ok := newMemoryBackend().(*memoryBackend); !ok {
		t.Fatal("want *memoryBackend")
	}
}
