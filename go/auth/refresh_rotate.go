//ff:func feature=auth type=util control=sequence
//ff:what RefreshRotate — do: refresh token 을 검증하고 같은 claims 로 새 access·refresh 토큰을 서명한다 (저장소 없음, 순수 함수)
package auth

import (
	"errors"
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func refreshRotate
// @error 401
// @description refresh token 을 검증하고 같은 claims 로 새 access·refresh 토큰을 서명한다 (폐기 확인·저장은 호출 op 가 model 로)

// RefreshRotate is a do that touches no storage. It verifies the input
// refresh-token (HS256 signature, expiry, typ = "refresh"), then signs a new
// access token (AccessTTL) and refresh token (RefreshTTL) carrying the same
// claims. The token's own exp, jti and typ are dropped before re-signing, so
// claims are exactly what the issuer signed.
//
// It writes claims (map[string]any, numbers as in VerifyToken: int64 when
// integral, else float64), old-hash (sha256 hex of the input token),
// access-token, refresh-token, refresh-hash (sha256 hex of the new refresh
// token) and expires-at (the new refresh token's expiry).
//
// Revocation is the calling op's job through its model: revoke the row of
// old-hash if it is still active (none → 401, which also catches reuse),
// then store refresh-hash with expires-at. Every failure here stops the
// workflow (callers map it to 401).
func RefreshRotate(ctx toulmin.Context, backing toulmin.Backing) error {
	refreshToken, err := toulmin.Arg[string](ctx, backing, "refresh-token")
	if err != nil {
		return err
	}
	claims, err := parseToken(refreshToken)
	if err != nil {
		return fmt.Errorf("auth: verify refresh token: %w", err)
	}
	if claims["typ"] != refreshTyp {
		return errors.New("auth: access token used as refresh token")
	}
	delete(claims, "exp")
	delete(claims, "jti")
	delete(claims, "typ")

	cfg := currentConfig()
	access, _, err := signToken(cfg, cfg.AccessTTL, "AccessTTL", claims)
	if err != nil {
		return fmt.Errorf("auth: issue access token: %w", err)
	}
	refresh, exp, err := signToken(cfg, cfg.RefreshTTL, "RefreshTTL", claims)
	if err != nil {
		return fmt.Errorf("auth: issue refresh token: %w", err)
	}

	if err := backing.Set(ctx, "claims", plainNumbers(map[string]any(claims))); err != nil {
		return err
	}
	if err := backing.Set(ctx, "old-hash", refreshTokenHash(refreshToken)); err != nil {
		return err
	}
	if err := backing.Set(ctx, "access-token", access); err != nil {
		return err
	}
	if err := backing.Set(ctx, "refresh-token", refresh); err != nil {
		return err
	}
	if err := backing.Set(ctx, "refresh-hash", refreshTokenHash(refresh)); err != nil {
		return err
	}
	return backing.Set(ctx, "expires-at", exp)
}
