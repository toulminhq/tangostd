//ff:func feature=queue type=util control=sequence
//ff:what TestWithDelay — Delay 만 바꾼다
package queue

import "testing"

func TestWithDelay(t *testing.T) {
	cfg := PublishConfig{Priority: "high"}
	WithDelay(30)(&cfg)
	if cfg != (PublishConfig{Delay: 30, Priority: "high"}) {
		t.Fatalf("got %+v", cfg)
	}
}
