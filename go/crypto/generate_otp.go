//ff:func feature=crypto type=util control=sequence
//ff:what GenerateOTP — do: TOTP 시크릿과 QR 프로비저닝 URL을 만들어 secret·url로 쓴다
package crypto

import (
	"github.com/pquerna/otp/totp"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func generateOTP
// @description TOTP 시크릿과 QR 프로비저닝 URL을 생성한다
//
// GenerateOTP reads issuer and account-name and writes secret (base32 TOTP
// secret) and url (otpauth://totp/... for a QR code). An error from
// totp.Generate (e.g. an empty issuer or account-name) is returned as is.
func GenerateOTP(ctx toulmin.Context, backing toulmin.Backing) error {
	issuer, err := toulmin.Arg[string](ctx, backing, "issuer")
	if err != nil {
		return err
	}
	accountName, err := toulmin.Arg[string](ctx, backing, "account-name")
	if err != nil {
		return err
	}
	key, err := totp.Generate(totp.GenerateOpts{Issuer: issuer, AccountName: accountName})
	if err != nil {
		return err
	}
	if err := backing.Set(ctx, "secret", key.Secret()); err != nil {
		return err
	}
	return backing.Set(ctx, "url", key.URL())
}
