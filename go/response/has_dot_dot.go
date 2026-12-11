//ff:func feature=response type=util control=iteration dimension=1
//ff:what hasDotDot — 경로의 요소 중 ".." 가 있는지 ("/"·"\" 둘 다 구분자로 본다)
package response

import "strings"

// hasDotDot reports whether any element of p, split on "/" and "\", is
// "..". A File path built from request data ("uploads/" + name) must not
// climb out of its directory with "../".
func hasDotDot(p string) bool {
	for _, el := range strings.FieldsFunc(p, func(r rune) bool { return r == '/' || r == '\\' }) {
		if el == ".." {
			return true
		}
	}
	return false
}
