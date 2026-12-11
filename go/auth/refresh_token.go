//ff:func feature=auth type=util control=sequence
//ff:what RefreshToken — do: claims 로 HS256 리프레시 토큰을 서명해 refresh-token·expires-at·hash 로 낸다
package auth

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// RefreshToken is a do: IssueToken with Config.RefreshTTL. It writes
// refresh-token, expires-at and hash (the token's sha256 hex, as
// HashRefreshToken). It stores nothing: the issuing op saves hash (with
// expires-at) through its model so a later refresh can be checked against
// it.
func RefreshToken(ctx toulmin.Context, specs toulmin.Specs) error {
	claims, _ := specs.Get(ctx, "claims")
	cfg := currentConfig()
	token, exp, err := signToken(cfg, cfg.RefreshTTL, "RefreshTTL", claims)
	if err != nil {
		return err
	}
	if err := specs.Set(ctx, "refresh-token", token); err != nil {
		return err
	}
	if err := specs.Set(ctx, "expires-at", exp); err != nil {
		return err
	}
	return specs.Set(ctx, "hash", refreshTokenHash(token))
}
