//ff:func feature=response type=util control=sequence
//ff:what Cookie — do: Set-Cookie 하나를 더한다 (기본 HttpOnly·Secure·SameSite=Lax·Path=/)
package response

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Cookie adds a Set-Cookie to the response, kept whatever response-kind do
// runs before or after:
//
//	{name: "sid", value: 맥락["sess"]["token"], max-age: 86400} 로 `response`.`Cookie` 한다
//
// Inputs: name (string, required), value (string), max-age (int64 seconds;
// 0 or missing = session cookie, negative = delete — see ClearCookie), path
// (default "/"), domain (default host-only), secure and http-only (bool,
// default true — TANGO has no bool literal, so turning one off reads a bool
// from ctx), same-site ("lax" default, "strict", "none"; none needs secure).
// Defaults follow tangostd auth's session cookies.
func Cookie(ctx toulmin.Context, backing toulmin.Backing) error {
	c, err := readCookie(ctx, backing)
	if err != nil {
		return err
	}
	addCookie(ctx, c)
	return nil
}
