//ff:func feature=queue type=util control=sequence
//ff:what TestApplyPublishOpts — 옵션 없으면 priority normal, 옵션은 순서대로 적용
package queue

import "testing"

func TestApplyPublishOpts(t *testing.T) {
	if cfg := applyPublishOpts(nil); cfg != (PublishConfig{Priority: "normal"}) {
		t.Fatalf("default: %+v", cfg)
	}
	cfg := applyPublishOpts([]PublishOption{WithDelay(10), WithPriority("high"), WithPriority("low")})
	if cfg != (PublishConfig{Delay: 10, Priority: "low"}) {
		t.Fatalf("opts: %+v", cfg)
	}
}
