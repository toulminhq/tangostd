//ff:func feature=policy type=util control=sequence
//ff:what sameIP — 두 IP 문자열이 같은 주소인지 (IPv4-mapped IPv6 는 IPv4 로 본다, IP 가 아니면 문자열이 같을 때만, 빈 값은 거짓)
package policy

import "net/netip"

// sameIP reports whether a and b name the same address. Both are parsed
// with net/netip and compared after Unmap, so "::ffff:10.0.0.1" matches
// "10.0.0.1" and "2001:DB8::1" matches "2001:db8::1" — a block list is not
// bypassed by another spelling of the same address. Strings that are not IP
// addresses match only when equal, and an empty string matches nothing.
func sameIP(a, b string) bool {
	if a == "" || b == "" {
		return false
	}
	pa, errA := netip.ParseAddr(a)
	pb, errB := netip.ParseAddr(b)
	if errA != nil || errB != nil {
		return a == b
	}
	return pa.Unmap() == pb.Unmap()
}
