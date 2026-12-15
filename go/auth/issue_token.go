//ff:func feature=auth type=util control=sequence
//ff:what IssueToken — do: claims 로 HS256 액세스 토큰을 서명해 access-token·expires-at 으로 낸다
package auth

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IssueToken is a do: it signs a new HS256 access token carrying the input
// claims (optional; a struct with JSON tags or a map, nil means none) plus
// `exp` = now + Config.AccessTTL, and writes access-token and expires-at
// (time.Time, equal to `exp`). The secret is read from
// os.Getenv(Config.SecretEnv) on every call. An unset SecretEnv, an empty
// secret, AccessTTL <= 0, or claims that are not a JSON object are errors.
func IssueToken(ctx toulmin.Context, backing toulmin.Backing) error {
	claims, _ := backing.Get(ctx, "claims")
	cfg := currentConfig()
	claims, err := sessionClaims(ctx, backing, cfg, claims)
	if err != nil {
		return err
	}
	token, exp, err := signToken(cfg, cfg.AccessTTL, "AccessTTL", claims)
	if err != nil {
		return err
	}
	if err := backing.Set(ctx, "access-token", token); err != nil {
		return err
	}
	return backing.Set(ctx, "expires-at", exp)
}
