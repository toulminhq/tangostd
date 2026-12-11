//ff:func feature=google type=util control=sequence
//ff:what identityParts — tokeninfo 에서 sub(공백 제거)·email(소문자)·@ 위치를 꺼내고 모양이 맞는지 본다
package google

import "strings"

// identityParts returns sub (trimmed), email (trimmed, lower-cased) and the
// index of the last "@" in email; ok is false unless sub is non-blank, email
// has a local part and a domain, and both are at most 255 bytes.
func identityParts(sub, email string) (string, string, int, bool) {
	sub = strings.TrimSpace(sub)
	email = strings.ToLower(strings.TrimSpace(email))
	at := strings.LastIndex(email, "@")
	ok := sub != "" && at > 0 && at < len(email)-1 && len(email) <= 255 && len(sub) <= 255
	return sub, email, at, ok
}
