//ff:type feature=mfa type=model
//ff:what mfa 인코딩 — TOTP 비밀(대문자 base32)과 백업 코드(소문자 base32), 둘 다 패딩 없음
package mfa

import "encoding/base32"

// b32 encodes TOTP secrets (RFC 4648 alphabet, no padding) for authenticator
// apps; lowerB32 encodes backup codes in lower case.
var (
	b32      = base32.StdEncoding.WithPadding(base32.NoPadding)
	lowerB32 = base32.NewEncoding("abcdefghijklmnopqrstuvwxyz234567").WithPadding(base32.NoPadding)
)
