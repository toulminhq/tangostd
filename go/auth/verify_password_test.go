//ff:func feature=auth type=util control=sequence
//ff:what TestVerifyPassword — 일치하면 +1, 불일치·DummyHash·잘못된 해시·입력 오류는 -1 과 근거, 빈 해시는 ErrNoPasswordHash
package auth

import (
	"errors"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"golang.org/x/crypto/bcrypt"
)

func TestVerifyPassword(t *testing.T) {
	ctx := toulmin.NewContext()
	hash, _ := bcrypt.GenerateFromPassword([]byte("s3cret"), bcrypt.MinCost)
	backing := func(h, p any) toulmin.Backing {
		return toulmin.Backing{toulmin.InSpec{Name: "password-hash", Value: h}, toulmin.InSpec{Name: "password", Value: p}}
	}
	if v, ev := VerifyPassword(ctx, backing(string(hash), "s3cret")); v != 1 || ev != nil {
		t.Fatalf("match: %v, %v", v, ev)
	}
	if v, ev := VerifyPassword(ctx, backing(string(hash), "wrong")); v != -1 || !errors.Is(ev.(error), bcrypt.ErrMismatchedHashAndPassword) {
		t.Fatalf("mismatch: %v, %v", v, ev)
	}
	if v, ev := VerifyPassword(ctx, backing(DummyHash, "anything")); v != -1 || ev == nil {
		t.Fatalf("DummyHash: %v, %v", v, ev)
	}
	if v, ev := VerifyPassword(ctx, backing("short", "x")); v != -1 || !errors.Is(ev.(error), bcrypt.ErrHashTooShort) {
		t.Fatalf("bad hash: %v, %v", v, ev)
	}
	if v, ev := VerifyPassword(ctx, toulmin.Backing{toulmin.InSpec{Name: "password", Value: "x"}}); v != -1 || ev != ErrNoPasswordHash {
		t.Fatalf("missing hash: %v, %v", v, ev)
	}
	if v, ev := VerifyPassword(ctx, backing("", "dummy")); v != -1 || ev != ErrNoPasswordHash {
		t.Fatalf("empty hash: %v, %v", v, ev)
	}
	if v, ev := VerifyPassword(ctx, backing(42, "x")); v != -1 || ev == nil || ev == ErrNoPasswordHash {
		t.Fatalf("mistyped hash: %v, %v", v, ev)
	}
	if v, ev := VerifyPassword(ctx, toulmin.Backing{toulmin.InSpec{Name: "password-hash", Value: string(hash)}}); v != -1 || ev == nil {
		t.Fatalf("missing password: %v, %v", v, ev)
	}
}
