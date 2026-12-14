//ff:func feature=mfa type=util control=sequence
//ff:what CheckTotp — do: 인증 앱 코드를 확인해(SHA-1·6자리·30초, 앞뒤 한 칸, 쓴 칸 이하 거절) failed·step 을 낸다
package mfa

import (
	"strings"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// CheckTotp is a do. Inputs: user-id (int64), secret-enc (NewTotpSecret's
// ciphertext), code (the user's code; spaces are ignored), last-used-step
// (int64, the last step already accepted), key-env and domain. It writes
// failed (bool) and step (int64): a code that is not 6 digits, or matches
// no step in now-1..now+1 above last-used-step, gives failed=true, step=0;
// otherwise failed=false and step is the matched step, which the caller
// claims atomically in storage. A secret that cannot be decrypted (missing or
// wrong key, damaged ciphertext, another user's row) is an error, not a
// failed code.
func CheckTotp(ctx toulmin.Context, backing toulmin.Backing) error {
	userID, err := toulmin.Arg[int64](ctx, backing, "user-id")
	if err != nil {
		return err
	}
	secretEnc, err := toulmin.Arg[string](ctx, backing, "secret-enc")
	if err != nil {
		return err
	}
	code, err := toulmin.Arg[string](ctx, backing, "code")
	if err != nil {
		return err
	}
	lastUsed, err := toulmin.Arg[int64](ctx, backing, "last-used-step")
	if err != nil {
		return err
	}
	keyEnv, domain, err := keyInputs(ctx, backing)
	if err != nil {
		return err
	}
	key, err := decryptSecret(keyEnv, domain, userID, secretEnc)
	if err != nil {
		return err
	}
	code = strings.ReplaceAll(strings.TrimSpace(code), " ", "")
	matched := int64(-1)
	if len(code) == totpDigits && strings.Trim(code, "0123456789") == "" {
		matched = matchStep(key, code, now().Unix()/totpPeriod, lastUsed)
	}
	if err := backing.Set(ctx, "failed", matched < 0); err != nil {
		return err
	}
	return backing.Set(ctx, "step", max(matched, 0))
}
