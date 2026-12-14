//ff:func feature=crypto type=rule control=sequence
//ff:what VerifyOTP — rule: TOTP 코드가 시크릿과 맞으면 +1, 아니면 -1(근거 error)
package crypto

import (
	"fmt"

	"github.com/pquerna/otp/totp"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func verifyOTP
// @description TOTP 코드가 시크릿과 일치하는지 검증한다
// @error invalid OTP code
//
// VerifyOTP reads code (the user's 6-digit code) and secret (the stored
// base32 secret). It returns +1 when the code is valid now, and -1 with the
// error "invalid OTP code" as evidence when it is not. A missing or mistyped
// input is also -1, with that input error as evidence.
func VerifyOTP(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	code, err := toulmin.Arg[string](ctx, backing, "code")
	if err != nil {
		return -1, err
	}
	secret, err := toulmin.Arg[string](ctx, backing, "secret")
	if err != nil {
		return -1, err
	}
	if !totp.Validate(code, secret) {
		return -1, fmt.Errorf("invalid OTP code")
	}
	return 1, nil
}
