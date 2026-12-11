//ff:func feature=client type=util control=selection
//ff:what browserOf — User-Agent 에서 흔한 브라우저 이름을 알아낸다 (모르면 "")
package client

import "strings"

// browserOf names the browser in ua. Order matters: Edge, Opera and Samsung
// Internet UAs also contain "Chrome/", and Chrome's contains "Safari/".
func browserOf(ua string) string {
	has := func(s string) bool { return strings.Contains(ua, s) }
	switch {
	case ua == "":
		return ""
	case has("Edg/") || has("EdgA/") || has("EdgiOS/"):
		return "Edge"
	case has("OPR/") || has("Opera"):
		return "Opera"
	case has("SamsungBrowser/"):
		return "Samsung Internet"
	case has("Firefox/") || has("FxiOS/"):
		return "Firefox"
	case has("CriOS/") || has("Chrome/") || has("Chromium/"):
		return "Chrome"
	case has("Safari/") && (has("Version/") || has("Mobile/")):
		return "Safari"
	case strings.HasPrefix(ua, "curl/"):
		return "curl"
	case strings.HasPrefix(ua, "hurl/"):
		return "Hurl"
	default:
		return ""
	}
}
