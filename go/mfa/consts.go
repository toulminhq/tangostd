//ff:type feature=mfa type=model
//ff:what mfa 상수 — TOTP 자릿수·주기, 암호문 접두사, 백업 코드 개수
package mfa

// TOTP parameters (RFC 6238: SHA-1, 6 digits, 30-second steps), the stored
// secret format prefix and the number of backup codes per set.
const (
	totpDigits      = 6
	totpPeriod      = 30
	encPrefix       = "v1:"
	backupCodeCount = 10
)
