//ff:func feature=response type=util control=selection
//ff:what isRedirectStatus — 301, 302, 303, 307, 308
package response

// isRedirectStatus reports whether s is a redirect status with a Location.
func isRedirectStatus(s int64) bool {
	switch s {
	case 301, 302, 303, 307, 308:
		return true
	default:
		return false
	}
}
