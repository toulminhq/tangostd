//ff:func feature=queue type=util control=sequence
//ff:what TestWithPriority — Priority 만 바꾼다
package queue

import "testing"

func TestWithPriority(t *testing.T) {
	cfg := PublishConfig{Delay: 5}
	WithPriority("high")(&cfg)
	if cfg != (PublishConfig{Delay: 5, Priority: "high"}) {
		t.Fatalf("got %+v", cfg)
	}
}
