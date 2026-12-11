//ff:func feature=auth type=util control=sequence
//ff:what parseToken — HS256 JWT 의 서명·만료(exp 필수)를 검증하고 claims 를 돌려준다 (VerifyToken·RefreshRotate 공용)
package auth

import "github.com/golang-jwt/jwt/v5"

// parseToken parses token as an HS256-signed JWT and returns its claim set,
// numbers kept as json.Number (no float64 rounding of large integer IDs).
// Only HS256 is accepted; jwt.WithValidMethods rejects every other alg
// (alg-confusion, alg=none) before the key is looked up. A token without
// `exp` is refused (every token signToken makes has one).
func parseToken(token string) (jwt.MapClaims, error) {
	secret, err := jwtSecret(currentConfig())
	if err != nil {
		return nil, err
	}
	claims := jwt.MapClaims{}
	_, err = jwt.ParseWithClaims(token, claims, func(*jwt.Token) (any, error) {
		return []byte(secret), nil
	}, jwt.WithValidMethods([]string{"HS256"}), jwt.WithJSONNumber(), jwt.WithExpirationRequired())
	if err != nil {
		return nil, err
	}
	return claims, nil
}
