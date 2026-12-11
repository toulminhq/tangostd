//ff:func feature=client type=util control=selection
//ff:what deviceOf — User-Agent 와 OS 로 기기 종류(tablet·mobile·desktop)를 정한다 (모르면 "")
package client

import "strings"

// deviceOf classifies the device: tablet, mobile, desktop when the OS is
// known, otherwise "".
func deviceOf(ua, os string) string {
	has := func(s string) bool { return strings.Contains(ua, s) }
	switch {
	case has("iPad") || has("Tablet") || (has("Android") && !has("Mobile")):
		return "tablet"
	case has("iPhone") || has("iPod") || has("Mobile"):
		return "mobile"
	case os != "":
		return "desktop"
	default:
		return ""
	}
}
