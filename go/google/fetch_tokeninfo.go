//ff:func feature=google type=util control=sequence
//ff:what FetchTokeninfo — do: ID 토큰을 Google tokeninfo 로 보내 서명·만료를 확인받고 클레임을 tokeninfo map 으로 낸다 (실패는 unauthorized)
package google

import (
	"context"
	"fmt"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// FetchTokeninfo is a do. Inputs: id-token (from Google Identity Services)
// and the optional base-url-env, the NAME of an environment variable that
// replaces https://oauth2.googleapis.com (for a local mock; https, or http
// on a loopback host only). A token that is
// not JWT-shaped is rejected without a request. It writes tokeninfo, a
// map[string]any with the string claims iss, aud, sub, email,
// email-verified, exp and name, unchecked: ValidateClaims checks them.
// A malformed token or a failed lookup is an unauthorized errors.ServiceError; a
// missing or mistyped input is a plain error. The request uses the Init
// client and a 5-second timeout.
func FetchTokeninfo(ctx toulmin.Context, backing toulmin.Backing) error {
	token, err := toulmin.Arg[string](ctx, backing, "id-token")
	if err != nil {
		return err
	}
	envName, err := toulmin.OptArg[string](ctx, backing, "base-url-env")
	if err != nil {
		return err
	}
	if !isJWTShape(token) {
		return &toulminerrors.ServiceError{Code: "unauthorized", Cause: fmt.Errorf("google id token: malformed")}
	}
	c, cancel := context.WithTimeout(toulmin.GoContext(ctx), requestTimeout)
	defer cancel()
	info, err := getTokeninfo(c, baseURL(envName), token)
	if err != nil {
		return &toulminerrors.ServiceError{Code: "unauthorized", Cause: err}
	}
	return backing.Set(ctx, "tokeninfo", map[string]any{
		"iss":            info.Iss,
		"aud":            info.Aud,
		"sub":            info.Sub,
		"email":          info.Email,
		"email-verified": info.EmailVerified,
		"exp":            info.Exp,
		"name":           info.Name,
	})
}
