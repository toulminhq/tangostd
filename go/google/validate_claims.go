//ff:func feature=google type=util control=sequence
//ff:what ValidateClaims — do: tokeninfo 클레임을 클라이언트 ID·발급자·만료·이메일 확인으로 검사해 신원(sub·email·display-name)을 google 로 낸다 (실패는 unauthorized)
package google

import (
	"os"
	"strings"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// ValidateClaims is a do. Inputs: tokeninfo (FetchTokeninfo's map) and
// client-id-env, the NAME of the environment variable holding the OAuth
// client ID (read on every call; unset rejects every token). It writes
// google, a map[string]any with sub (the account identifier — not the
// email), email (lower-cased) and display-name. A claim that fails the
// checks of checkClaims is an unauthorized errors.ServiceError; a missing or mistyped
// input is a plain error. It reads only the environment and the clock.
func ValidateClaims(ctx toulmin.Context, backing toulmin.Backing) error {
	info, err := toulmin.Arg[map[string]any](ctx, backing, "tokeninfo")
	if err != nil {
		return err
	}
	envName, err := toulmin.Arg[string](ctx, backing, "client-id-env")
	if err != nil {
		return err
	}
	identity, err := checkClaims(info, strings.TrimSpace(os.Getenv(envName)))
	if err != nil {
		return &toulminerrors.ServiceError{Code: "unauthorized", Cause: err}
	}
	return backing.Set(ctx, "google", identity)
}
