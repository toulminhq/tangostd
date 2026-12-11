//ff:func feature=auth type=util control=sequence
//ff:what HashRefreshToken — do: refresh token 의 sha256 hex 를 hash 로 낸다 (Logout op 가 이 해시로 model 행을 폐기)
package auth

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// HashRefreshToken is a do: it writes the sha256 hex digest of the input
// token to hash — the same value RefreshToken and RefreshRotate emit as hash
// / refresh-hash / old-hash. The calling op stores and looks up refresh
// tokens through its model by this hash only; this function touches no
// storage. A Logout op hashes the presented refresh token with it and
// revokes the matching row through the model.
func HashRefreshToken(ctx toulmin.Context, specs toulmin.Specs) error {
	token, err := toulmin.Arg[string](ctx, specs, "token")
	if err != nil {
		return err
	}
	return specs.Set(ctx, "hash", refreshTokenHash(token))
}
