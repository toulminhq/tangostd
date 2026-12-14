//ff:func feature=mfa type=util control=sequence
//ff:what NewTotpSecret — do: 160비트 TOTP 비밀을 만들어 base32 비밀·otpauth URI(화면용)와 사용자에 묶인 AES-256-GCM 암호문(DB용)을 낸다
package mfa

import (
	"crypto/rand"
	"errors"
	"net/url"
	"strconv"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// NewTotpSecret is a do. Inputs: user-id (int64, > 0), account-name (shown in
// the authenticator app, e.g. the email), issuer (the app name in the
// otpauth URI), key-env and domain (see keyInputs). It draws 20 random bytes
// and writes
//
//	secret      — base32 without padding; show it once in the response
//	secret-enc  — "v1:" + base64(nonce || AES-256-GCM ciphertext), AAD bound to user-id; store it
//	otpauth-uri — otpauth://totp/<issuer>:<account-name>?secret&issuer&algorithm=SHA1&digits=6&period=30
//
// A non-positive user-id or a missing or malformed master key is an error.
func NewTotpSecret(ctx toulmin.Context, backing toulmin.Backing) error {
	userID, err := toulmin.Arg[int64](ctx, backing, "user-id")
	if err != nil {
		return err
	}
	accountName, err := toulmin.Arg[string](ctx, backing, "account-name")
	if err != nil {
		return err
	}
	issuer, err := toulmin.Arg[string](ctx, backing, "issuer")
	if err != nil {
		return err
	}
	keyEnv, domain, err := keyInputs(ctx, backing)
	if err != nil {
		return err
	}
	if userID <= 0 {
		return errors.New("mfa: user id required")
	}
	raw := make([]byte, 20)
	_, _ = rand.Read(raw) // never fails since Go 1.24
	enc, err := encryptSecret(keyEnv, domain, userID, raw)
	if err != nil {
		return err
	}
	secret := b32.EncodeToString(raw)
	q := url.Values{}
	q.Set("secret", secret)
	q.Set("issuer", issuer)
	q.Set("algorithm", "SHA1")
	q.Set("digits", strconv.Itoa(totpDigits))
	q.Set("period", strconv.Itoa(totpPeriod))
	uri := "otpauth://totp/" + url.PathEscape(issuer+":"+accountName) + "?" + q.Encode()
	if err := backing.Set(ctx, "secret", secret); err != nil {
		return err
	}
	if err := backing.Set(ctx, "secret-enc", enc); err != nil {
		return err
	}
	return backing.Set(ctx, "otpauth-uri", uri)
}
