//ff:func feature=client type=util control=selection
//ff:what osOf — User-Agent 에서 흔한 OS 이름을 알아낸다 (모르면 "")
package client

import "strings"

// osOf names the operating system in ua. iOS is checked before macOS
// because iPad UAs may also say "Mac OS X".
func osOf(ua string) string {
	has := func(s string) bool { return strings.Contains(ua, s) }
	switch {
	case ua == "":
		return ""
	case has("Windows"):
		return "Windows"
	case has("iPhone") || has("iPad") || has("iPod"):
		return "iOS"
	case has("Android"):
		return "Android"
	case has("CrOS"):
		return "ChromeOS"
	case has("Macintosh") || has("Mac OS X"):
		return "macOS"
	case has("Linux"):
		return "Linux"
	default:
		return ""
	}
}
