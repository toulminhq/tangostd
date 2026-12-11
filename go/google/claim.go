//ff:func feature=google type=util control=sequence
//ff:what claim — tokeninfo map 의 문자열 클레임 (없거나 문자열이 아니면 "")
package google

// claim returns m[key] when it is a string, else "".
func claim(m map[string]any, key string) string {
	s, _ := m[key].(string)
	return s
}
