//ff:func feature=crypto type=util control=sequence
//ff:what HashToken — do: 토큰의 SHA-256 hex 를 hash 로 낸다 (DB 에는 평문 대신 이 값만 저장)
package crypto

import (
	"crypto/sha256"
	"encoding/hex"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// HashToken is a do: it writes the SHA-256 of token as 64 lowercase hex
// characters to hash. Reset, verification and opaque session tokens are
// stored only as this hash and looked up by hashing the presented token.
func HashToken(ctx toulmin.Context, backing toulmin.Backing) error {
	token, err := toulmin.Arg[string](ctx, backing, "token")
	if err != nil {
		return err
	}
	sum := sha256.Sum256([]byte(token))
	return backing.Set(ctx, "hash", hex.EncodeToString(sum[:]))
}
