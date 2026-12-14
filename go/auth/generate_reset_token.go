//ff:func feature=auth type=util control=sequence
//ff:what GenerateResetToken — do: NewOpaqueToken 과 같다 (ssac @func generateResetToken 이름 유지)
package auth

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// @func generateResetToken
// @description 비밀번호 리셋용 32바이트 랜덤 hex 토큰을 생성한다

// GenerateResetToken is NewOpaqueToken under the ssac name: it writes the
// 64-character hex token to token and, when declared, its SHA-256 hex to
// hash.
func GenerateResetToken(ctx toulmin.Context, backing toulmin.Backing) error {
	return NewOpaqueToken(ctx, backing)
}
