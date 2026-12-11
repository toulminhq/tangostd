//ff:type feature=auth type=model
//ff:what auth 패키지 sentinel errors
package auth

import "errors"

// ErrNoPasswordHash — VerifyPassword evidence when password-hash is empty
// (no such account, or an account without a password).
var ErrNoPasswordHash = errors.New("auth: no password hash")
