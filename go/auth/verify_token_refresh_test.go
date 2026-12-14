//ff:func feature=auth type=util control=sequence
//ff:what TestVerifyTokenRefusesRefresh — 리프레시 토큰(typ=refresh)은 VerifyToken 이 거절하고, 같은 claims 의 액세스 토큰은 통과한다
package auth

import (
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestVerifyTokenRefusesRefresh(t *testing.T) {
	useJWTConfig(t)
	cfg := currentConfig()
	access, _, err := signToken(cfg, time.Minute, "AccessTTL", sampleClaim{UserID: 9})
	if err != nil {
		t.Fatal(err)
	}
	refresh, _, err := signToken(cfg, time.Hour, "RefreshTTL", sampleClaim{UserID: 9})
	if err != nil {
		t.Fatal(err)
	}
	out := toulmin.OutSpec{Name: "claims", Path: []string{"me"}}
	if err := VerifyToken(toulmin.NewContext(), toulmin.Backing{toulmin.InSpec{Name: "token", Value: access}, out}); err != nil {
		t.Fatalf("access token: %v", err)
	}
	err = VerifyToken(toulmin.NewContext(), toulmin.Backing{toulmin.InSpec{Name: "token", Value: refresh}, out})
	if err == nil || err.Error() != "auth: refresh token used as access token" {
		t.Fatalf("refresh token as access: %v", err)
	}
}
