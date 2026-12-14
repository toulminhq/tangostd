//ff:func feature=auth type=util control=sequence
//ff:what VerifyToken — do: HS256 JWT 를 검증하고 claim 집합을 claims 로 낸다 (실패 시 멈춤)
package auth

import (
	"errors"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// VerifyToken is a do: it verifies the input token as an HS256-signed,
// unexpired JWT and writes its claim set to claims as map[string]any. JSON
// numbers come out as int64 when they are integers (IDs beyond 2^53 stay
// exact) and float64 otherwise. Only HS256 is accepted; any other alg, a bad
// signature, an expired token, a token without `exp`, a refresh token
// (`typ` = "refresh"), or a missing secret is an error, which stops the
// workflow (callers map it to 401).
func VerifyToken(ctx toulmin.Context, backing toulmin.Backing) error {
	token, err := toulmin.Arg[string](ctx, backing, "token")
	if err != nil {
		return err
	}
	claims, err := parseToken(token)
	if err != nil {
		return err
	}
	if claims["typ"] == refreshTyp {
		return errors.New("auth: refresh token used as access token")
	}
	return backing.Set(ctx, "claims", plainNumbers(map[string]any(claims)))
}
