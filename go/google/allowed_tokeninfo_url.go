//ff:func feature=google type=util control=selection
//ff:what allowedTokeninfoURL — tokeninfo 주소가 https 이거나 루프백 호스트의 http 인지 (그 밖은 거절)
package google

import (
	"net/netip"
	"net/url"
)

// allowedTokeninfoURL reports whether u may be asked to vouch for an ID
// token: any https address, or plain http only on a loopback host
// (localhost, 127.0.0.0/8, ::1) for a local mock. FetchTokeninfo trusts the
// answer as Google's, so an http address on the network would let anyone on
// the path forge a tokeninfo answer.
func allowedTokeninfoURL(u *url.URL) bool {
	switch u.Scheme {
	case "https":
		return true
	case "http":
		host := u.Hostname()
		if host == "localhost" {
			return true
		}
		ip, err := netip.ParseAddr(host)
		return err == nil && ip.IsLoopback()
	default:
		return false
	}
}
