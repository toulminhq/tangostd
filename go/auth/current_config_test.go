//ff:func feature=auth type=util control=sequence
//ff:what TestCurrentConfig — currentConfig 가 마지막 Configure 값의 스냅샷을 돌려준다
package auth

import "testing"

func TestCurrentConfig(t *testing.T) {
	t.Cleanup(func() { Configure(Config{}) })
	Configure(Config{})
	if got := currentConfig(); got != (Config{}) {
		t.Fatalf("want zero Config, got %+v", got)
	}
	Configure(Config{Mode: "hybrid"})
	snap := currentConfig()
	Configure(Config{Mode: "bearer"})
	if snap.Mode != "hybrid" {
		t.Fatalf("snapshot changed: %+v", snap)
	}
}
