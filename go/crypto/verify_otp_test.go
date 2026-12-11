//ff:func feature=crypto type=util control=iteration dimension=1
//ff:what TestVerifyOTP — +1 for the current code; -1 with evidence for a wrong code or bad input
package crypto

import (
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"github.com/pquerna/otp/totp"
)

func TestVerifyOTP(t *testing.T) {
	const secret = "JBSWY3DPEHPK3PXP"
	code, err := totp.GenerateCode(secret, time.Now())
	if err != nil {
		t.Fatal(err)
	}
	ctx := toulmin.NewContext()
	sec := toulmin.InSpec{Name: "secret", Value: secret}
	if v, ev := VerifyOTP(ctx, toulmin.Specs{toulmin.InSpec{Name: "code", Value: code}, sec}); v != 1 || ev != nil {
		t.Fatalf("valid: %v %v", v, ev)
	}
	bad := []toulmin.Specs{
		{},
		{toulmin.InSpec{Name: "code", Value: code}},
		{toulmin.InSpec{Name: "code", Value: "abcdef"}, sec},
	}
	for i, s := range bad {
		if v, ev := VerifyOTP(ctx, s); v != -1 || ev == nil {
			t.Fatalf("case %d: %v %v", i, v, ev)
		}
	}
}
