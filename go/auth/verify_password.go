//ff:func feature=auth type=rule control=sequence
//ff:what VerifyPassword — rule: bcrypt 해시와 평문이 일치하면 +1, 아니면 -1. 해시가 비면 DummyHash 로 시간을 맞추고 -1
package auth

import (
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"golang.org/x/crypto/bcrypt"
)

// @func verifyPassword
// @error 401
// @description 저장된 해시와 평문 비밀번호가 일치하는지 검증한다. 해시가 비었으면(없는 계정·비밀번호 없는 계정) 가짜 해시로 같은 시간을 쓰고 실패로 본다

// VerifyPassword is a rule: +1 when password matches password-hash, -1
// otherwise. password-hash is optional: when it is missing or empty (no such
// account, or an account without a password) the password is still compared
// against DummyHash so both paths pay the same bcrypt cost, and the result is
// -1 with ErrNoPasswordHash as evidence. Other -1 evidence is the bcrypt
// error (bcrypt.ErrMismatchedHashAndPassword, bcrypt.ErrHashTooShort, ...) or
// the input error. Callers map -1 to 401.
func VerifyPassword(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	hash, err := toulmin.OptArg[string](ctx, backing, "password-hash")
	if err != nil {
		return -1, err
	}
	password, err := toulmin.Arg[string](ctx, backing, "password")
	if err != nil {
		return -1, err
	}
	if hash == "" {
		_ = bcrypt.CompareHashAndPassword([]byte(DummyHash), []byte(password))
		return -1, ErrNoPasswordHash
	}
	if err := bcrypt.CompareHashAndPassword([]byte(hash), []byte(password)); err != nil {
		return -1, err
	}
	return 1, nil
}
