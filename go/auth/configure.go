//ff:func feature=auth type=util control=sequence
//ff:what Configure — 패키지 전역 JWT/쿠키 설정을 교체한다 (last-write-wins)
package auth

import "sync"

var (
	cfgMu     sync.RWMutex
	globalCfg Config
)

// Configure sets the package-level JWT configuration. Intended to be called
// once during application bootstrap (e.g. from main.go). Subsequent calls
// overwrite previous values (last-write-wins); callers needing strict
// one-time-init semantics should enforce that at their boot layer.
func Configure(cfg Config) {
	cfgMu.Lock()
	globalCfg = cfg
	cfgMu.Unlock()
}
