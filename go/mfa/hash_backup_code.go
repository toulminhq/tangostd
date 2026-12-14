//ff:func feature=mfa type=util control=sequence
//ff:what HashBackupCode — do: 입력한 백업 코드의 사용자에 묶인 HMAC-SHA256 hex 를 hash 로 낸다 (대소문자·하이픈·공백 무시)
package mfa

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// HashBackupCode is a do. Inputs: user-id (int64), code (as typed; case,
// hyphens, spaces and tabs are ignored), key-env and domain. It writes hash,
// the hex HMAC-SHA256 of "<user-id>:<normalized code>" under the
// "backup-code v1" sub-key — the value GenerateBackupCodes stored, so the
// caller looks the code up by it. A missing or malformed master key is an
// error.
func HashBackupCode(ctx toulmin.Context, backing toulmin.Backing) error {
	userID, err := toulmin.Arg[int64](ctx, backing, "user-id")
	if err != nil {
		return err
	}
	code, err := toulmin.Arg[string](ctx, backing, "code")
	if err != nil {
		return err
	}
	keyEnv, domain, err := keyInputs(ctx, backing)
	if err != nil {
		return err
	}
	key, err := subKey(keyEnv, domain, "backup-code v1")
	if err != nil {
		return err
	}
	return backing.Set(ctx, "hash", backupHash(key, userID, normalizeBackupCode(code)))
}
