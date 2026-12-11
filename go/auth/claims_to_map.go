//ff:func feature=auth type=util control=sequence
//ff:what claimsToMap — passthrough claims(any)를 JSON 왕복으로 jwt.MapClaims 로 바꾼다 (nil → 빈 맵)
package auth

import (
	"encoding/json"

	"github.com/golang-jwt/jwt/v5"
)

// claimsToMap converts the passthrough claims (any) to jwt.MapClaims via
// JSON round-trip, keeping numbers as json.Number so integer IDs beyond 2^53
// are signed exactly. A nil claims produces an empty map. Claims that do not
// marshal to a JSON object are an error.
func claimsToMap(in any) (jwt.MapClaims, error) {
	if in == nil {
		return jwt.MapClaims{}, nil
	}
	raw, err := json.Marshal(in)
	if err != nil {
		return nil, err
	}
	out := jwt.MapClaims{}
	if err := decodeJSONNumber(raw, &out); err != nil {
		return nil, err
	}
	return out, nil
}
