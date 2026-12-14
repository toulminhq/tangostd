//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what GenerateBackupCodes — do: 서로 다른 백업 코드 10개(xxxxx-xxxxx, 50비트)와 각 코드의 사용자에 묶인 HMAC-SHA256 을 낸다
package mfa

import (
	"crypto/rand"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// GenerateBackupCodes is a do. Inputs: user-id (int64), key-env and domain.
// It writes codes ([]string, ten distinct "xxxxx-xxxxx" codes of lower-case
// base32, 50 bits each; show them once) and hashes ([]string, the
// HashBackupCode hash of each code, in the same order; store only these). A
// missing or malformed master key is an error.
func GenerateBackupCodes(ctx toulmin.Context, backing toulmin.Backing) error {
	userID, err := toulmin.Arg[int64](ctx, backing, "user-id")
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
	codes := make([]string, 0, backupCodeCount)
	hashes := make([]string, 0, backupCodeCount)
	seen := map[string]bool{}
	for len(codes) < backupCodeCount {
		var b [7]byte
		_, _ = rand.Read(b[:]) // never fails since Go 1.24
		s := lowerB32.EncodeToString(b[:])[:10]
		if seen[s] {
			continue
		}
		seen[s] = true
		codes = append(codes, s[:5]+"-"+s[5:])
		hashes = append(hashes, backupHash(key, userID, s))
	}
	if err := backing.Set(ctx, "codes", codes); err != nil {
		return err
	}
	return backing.Set(ctx, "hashes", hashes)
}
