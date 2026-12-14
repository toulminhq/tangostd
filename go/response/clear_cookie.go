//ff:func feature=response type=util control=sequence
//ff:what ClearCookie — do: 쿠키를 지우는 Set-Cookie (Max-Age=0) 를 더한다
package response

import (
	"fmt"
	"net/http"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// ClearCookie adds a Set-Cookie that deletes the cookie name (MaxAge -1,
// rendered as Max-Age=0 by net/http). The browser matches name, path and
// domain, so give the path (default "/") and domain the cookie was set with.
// Secure, HttpOnly and SameSite=Lax as Cookie's defaults.
//
//	{name: "sid"} 로 `response`.`ClearCookie` 한다
func ClearCookie(ctx toulmin.Context, backing toulmin.Backing) error {
	name, err := toulmin.Arg[string](ctx, backing, "name")
	if err != nil {
		return err
	}
	if name == "" {
		return fmt.Errorf("response: ClearCookie: name is empty")
	}
	s, err := optStrings(ctx, backing, "path", "domain")
	if err != nil {
		return err
	}
	path := s["path"]
	if path == "" {
		path = "/"
	}
	addCookie(ctx, &http.Cookie{Name: name, Path: path, Domain: s["domain"], MaxAge: -1,
		Secure: true, HttpOnly: true, SameSite: http.SameSiteLaxMode})
	return nil
}
