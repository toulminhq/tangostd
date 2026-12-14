//ff:func feature=auth type=util control=sequence
//ff:what NewOpaqueToken — do: 32바이트 난수 hex 불투명 토큰(token)과 그 SHA-256 hex(hash)를 낸다
package auth

import (
	"crypto/rand"
	"crypto/sha256"
	"encoding/hex"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// NewOpaqueToken is a do: it writes an opaque one-time token — 32 random
// bytes as 64 hex characters — to token, and its SHA-256 hex to hash (the
// same value crypto.HashToken gives, so a store keeps only the hash and
// looks the token up by hashing it again). Reset, verification, MFA-pending
// and re-auth tokens all use it; either output may be left undeclared.
// crypto/rand.Read never returns an error (since Go 1.24 it crashes
// instead), so the only error path is an output write.
func NewOpaqueToken(ctx toulmin.Context, backing toulmin.Backing) error {
	b := make([]byte, 32)
	_, _ = rand.Read(b)
	token := hex.EncodeToString(b)
	sum := sha256.Sum256([]byte(token))
	if err := backing.Set(ctx, "token", token); err != nil {
		return err
	}
	return backing.Set(ctx, "hash", hex.EncodeToString(sum[:]))
}
