//ff:func feature=client type=util control=sequence
//ff:what Describe — do: ip·user-agent 를 잘라 다듬고 브라우저·OS·기기 종류를 알아내 info map 으로 낸다
package client

import (
	"strings"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// Describe is a do: it describes the requesting client for session and
// security-activity records. Inputs ip and user-agent are optional (missing
// means ""). It writes info, a map[string]any with keys
//
//	ip          — at most 45 bytes
//	user-agent  — trimmed, at most 512 bytes (cut on a UTF-8 boundary)
//	browser     — Chrome, Edge, Firefox, Safari, Opera, Samsung Internet, curl, Hurl, or ""
//	os          — Windows, macOS, iOS, Android, ChromeOS, Linux, or ""
//	device-type — desktop, mobile, tablet, or ""
//
// It only recognises common browsers and systems (for a user to tell their
// own devices apart, not exact device identification) and does no GeoIP.
func Describe(ctx toulmin.Context, backing toulmin.Backing) error {
	ip, err := toulmin.OptArg[string](ctx, backing, "ip")
	if err != nil {
		return err
	}
	ua, err := toulmin.OptArg[string](ctx, backing, "user-agent")
	if err != nil {
		return err
	}
	ua = truncateUTF8(strings.TrimSpace(ua), 512)
	os := osOf(ua)
	return backing.Set(ctx, "info", map[string]any{
		"ip":          truncateUTF8(ip, 45),
		"user-agent":  ua,
		"browser":     browserOf(ua),
		"os":          os,
		"device-type": deviceOf(ua, os),
	})
}
