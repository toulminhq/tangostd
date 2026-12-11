//ff:func feature=auth type=util control=sequence
//ff:what currentConfig — 패키지 전역 Config 스냅샷을 읽기 잠금 아래에서 돌려준다
package auth

// currentConfig returns a snapshot of the package-level Config under a
// read-lock. Internal helper shared by issue/refresh/verify and the cookie
// helpers.
func currentConfig() Config {
	cfgMu.RLock()
	defer cfgMu.RUnlock()
	return globalCfg
}
