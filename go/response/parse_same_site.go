//ff:func feature=response type=util control=selection
//ff:what parseSameSite — "lax" (default), "strict", "none" (case-insensitive) → http.SameSite
package response

import (
	"fmt"
	"net/http"
	"strings"
)

// parseSameSite maps a same-site input to http.SameSite; empty is Lax.
func parseSameSite(s string) (http.SameSite, error) {
	switch strings.ToLower(s) {
	case "", "lax":
		return http.SameSiteLaxMode, nil
	case "strict":
		return http.SameSiteStrictMode, nil
	case "none":
		return http.SameSiteNoneMode, nil
	default:
		return 0, fmt.Errorf("response: Cookie: same-site %q is not lax, strict or none", s)
	}
}
