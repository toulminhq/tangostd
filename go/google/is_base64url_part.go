//ff:func feature=google type=util control=iteration dimension=1
//ff:what isBase64URLPart — 비어 있지 않고 base64url 글자(A-Z a-z 0-9 - _)만 있는지
package google

// isBase64URLPart reports whether part is non-empty and only base64url
// characters, so it needs no URL encoding in the tokeninfo query.
func isBase64URLPart(part string) bool {
	if part == "" {
		return false
	}
	for _, r := range part {
		ok := (r >= 'A' && r <= 'Z') || (r >= 'a' && r <= 'z') || (r >= '0' && r <= '9') || r == '-' || r == '_'
		if !ok {
			return false
		}
	}
	return true
}
