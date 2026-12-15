//ff:type feature=auth type=model
//ff:what Funcs — auth 패키지의 TANGO 호출 함수 (비밀번호·리셋 토큰·JWT 발급/검증·refresh 회전·refresh 해시)
package auth

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"HashPassword": {Fn: HashPassword, Usage: `
in:
  password: string
out:
  hashed-password: string
`},
	"VerifyPassword": {Fn: VerifyPassword, Usage: `
in:
  password-hash: string
  password: string
`},
	"GenerateResetToken": {Fn: GenerateResetToken, Usage: `
out:
  token: string
  hash: string
`},
	"NewOpaqueToken": {Fn: NewOpaqueToken, Usage: `
out:
  token: string
  hash: string
`},
	"IssueToken": {Fn: IssueToken, Usage: `
in:
  claims: any
  session-start: string
out:
  access-token: string
  expires-at: time.Time
`},
	"RefreshToken": {Fn: RefreshToken, Usage: `
in:
  claims: any
  session-start: string
out:
  refresh-token: string
  expires-at: time.Time
  hash: string
`},
	"HashRefreshToken": {Fn: HashRefreshToken, Usage: `
in:
  token: string
out:
  hash: string
`},
	"VerifyToken": {Fn: VerifyToken, Usage: `
in:
  token: string
out:
  claims: map[string]any
`},
	"RefreshRotate": {Fn: RefreshRotate, Usage: `
in:
  refresh-token: string
out:
  claims: map[string]any
  old-hash: string
  access-token: string
  refresh-token: string
  refresh-hash: string
  expires-at: time.Time
`},
}
